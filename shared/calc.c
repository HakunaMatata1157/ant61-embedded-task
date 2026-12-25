#include "calc.h"

#include <math.h>

/* ============================ Part 1: text to number ============================
 * Call chain: calc_evaluate -> parse_sum -> parse_product -> parse_signed -> parse_primary.
 * A bracket in parse_primary calls parse_sum again, which is how nesting works; the
 * deeper a function is in the chain, the earlier its operator is worked out. */
/* Recursive descent parser. Each level handles one precedence:
 *   sum     = product { (+|-) product }
 *   product = signed  { (*|/) signed }
 *   signed  = { +|- } primary
 *   primary = number | "(" sum ")" | "sqrt" "(" sum ")"
 */
/* Parser state, shared by all of the parse_* functions. */
typedef struct {
    const char *text;  /* the expression being evaluated */
    uint8_t     pos;  /* index of the next character to read */
    uint8_t     depth;  /* how many brackets deep we are (limit CALC_MAX_DEPTH) */
    uint8_t     error_pos;  /* where the first error happened */
    CalcStatus  status;  /* CALC_OK until something goes wrong */
} Parser;

/* Declared ahead because parse_brackets, written above it, calls it (the recursion). */
static float parse_sum(Parser *p);

/* Records an error and where it happened. Returns 0 so callers can return it directly. */
static float fail(Parser *p, CalcStatus status, uint8_t pos)
{
    if (p->status == CALC_OK) {       /* keep the first error only */
        p->status    = status;
        p->error_pos = pos;
    }
    return 0.0f;
}

/* Skips spaces and returns the next character without using it up. */
static char peek(Parser *p)
{
    while (p->text[p->pos] == ' ' || p->text[p->pos] == '\t') p->pos++;  /* skip spaces and tabs */
    return p->text[p->pos];
}

/* Returns 1 for the characters 0 to 9. */
static uint8_t is_digit(char c) { return c >= '0' && c <= '9'; }

/* Checks the result of each calculation.
 * Any step that leaves the float range is reported instead of printing "inf". */
static float check_range(Parser *p, float value, uint8_t pos)
{
    if (isinf(value) || isnan(value)) return fail(p, CALC_ERR_OVERFLOW, pos);  /* inf or nan: report an overflow instead */
    return value;
}

/* Multiplies value by 10 to the power of exponent. */
static float scale_by_ten(float value, int16_t exponent)
{
    float power = 1.0f;
    int16_t n = exponent < 0 ? -exponent : exponent;  /* the size of the exponent; its sign decides multiply or divide at the end */

    /* Two steps for tiny results, so 10^n itself stays in range. */
    if (exponent < -30) {  /* very small exponent: divide by 10^30 first */
        value /= 1e30f;
        n -= 30;
    }
    if (n > 60) n = 60;  /* cap the loop: 10^60 is already past the float range (caught as an overflow later) */
    while (n-- > 0) power *= 10.0f;  /* power = 10^n */
    if (value == 0.0f) return 0.0f;  /* zero stays zero (avoids 0 x inf = nan) */
    return exponent < 0 ? value / power : value * power;  /* negative exponent divides, positive multiplies */
}

/* Reads a number such as 12, 4.25 or 1.5e8. */
static float parse_number(Parser *p)
{
    uint8_t  start = p->pos;  /* where the number starts (for error reports) */
    uint32_t digits = 0;  /* the digits read so far as one whole number, ignoring the point */
    int16_t  exponent = 0;  /* power of ten to apply to digits at the end */
    uint8_t  seen_digit = 0, seen_point = 0;  /* have we seen a digit / a decimal point yet? */

    /* Read digits and at most one decimal point. E.g. 4.25 gives digits = 425, exponent = -2. */
    for (;; p->pos++) {
        char c = p->text[p->pos];
        if (c == '.' && !seen_point) {  /* the first decimal point */
            seen_point = 1;
        } else if (is_digit(c)) {  /* a digit */
            seen_digit = 1;
            if (digits < 100000000UL) {            /* 9 digits is more than a float holds */
                digits = digits * 10 + (uint8_t)(c - '0');
                if (seen_point) exponent--;  /* after the point, each digit is one more decimal place */
            } else if (!seen_point) {  /* too many digits before the point: drop the digit, count it as a power of ten */
                exponent++;
            }
        } else {  /* anything else ends the number */
            break;
        }
    }
    if (!seen_digit) return fail(p, CALC_ERR_SYNTAX, start);  /* no digits at all, e.g. a lone decimal point */

    /* Optional exponent, so a printed result like 1.5e8 can be typed back in. */
    if (p->text[p->pos] == 'e' || p->text[p->pos] == 'E') {
        int16_t typed = 0;  /* the exponent as typed */
        uint8_t negative = 0;  /* 1 if it had a minus sign */
        p->pos++;  /* skip the e */
        if (p->text[p->pos] == '+' || p->text[p->pos] == '-') {  /* optional sign after the e */
            negative = p->text[p->pos] == '-';
            p->pos++;
        }
        if (!is_digit(p->text[p->pos])) return fail(p, CALC_ERR_SYNTAX, p->pos);  /* the e must be followed by at least one digit */
        while (is_digit(p->text[p->pos])) {
            if (typed < 1000) typed = typed * 10 + (p->text[p->pos] - '0');  /* stop growing past 1000 (far beyond the float range anyway) */
            p->pos++;
        }
        exponent += negative ? -typed : typed;  /* add the typed exponent to the decimal-place one */
    }
    return check_range(p, scale_by_ten((float)digits, exponent), start);  /* digits x 10^exponent, rejected if out of the float range */
}

/* Parses "( sum )". p->pos must be at the opening bracket. */
static float parse_brackets(Parser *p)
{
    uint8_t open = p->pos;  /* where the bracket is (for error reports) */
    float value;

    if (p->depth >= CALC_MAX_DEPTH) return fail(p, CALC_ERR_DEPTH, open);  /* too many nested brackets: stop before the stack runs out */
    p->depth++;  /* one level deeper */
    p->pos++;  /* skip the opening bracket */
    value = parse_sum(p);  /* the expression inside (this recursion is what allows nesting) */
    if (p->status != CALC_OK) return 0.0f;  /* an error inside: pass it up */
    if (peek(p) != ')') {  /* the next character must be the closing bracket */
        return fail(p, p->text[p->pos] == '\0' ? CALC_ERR_BRACKET : CALC_ERR_SYNTAX, p->pos);  /* end of the text: missing bracket; anything else: unexpected character */
    }
    p->pos++;  /* skip the closing bracket */
    p->depth--;  /* back out one level */
    return value;
}

/* Reads a single value: a number, a bracketed expression or sqrt(...). */
static float parse_primary(Parser *p)
{
    char c = peek(p);
    uint8_t start = p->pos;

    if (c == '(') return parse_brackets(p);  /* a bracketed expression */
    if (is_digit(c) || c == '.') return parse_number(p);  /* a number (it may start with the point, e.g. .5) */

    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {  /* a word: the only one allowed is sqrt */
        const char *name = "sqrt";  /* the name to match, letter by letter */
        float value;
        /* Match the letters of sqrt one by one; OR-ing with 0x20 turns A-Z into a-z. */
        while (*name && (p->text[p->pos] | 0x20) == *name) {   /* either case */
            p->pos++;
            name++;
        }
        if (*name) return fail(p, CALC_ERR_NAME, start);  /* the word was not sqrt */
        if (peek(p) != '(') return fail(p, CALC_ERR_SYNTAX, p->pos);  /* sqrt must be followed by a bracket */
        value = parse_brackets(p);  /* the value inside the brackets */
        if (p->status != CALC_OK) return 0.0f;
        if (value < 0.0f) return fail(p, CALC_ERR_NEG_SQRT, start);  /* no square roots of negative numbers */
        return (float)sqrt(value);  /* sqrt() works in double; convert back to float */
    }
    if (c == ')') return fail(p, p->depth ? CALC_ERR_SYNTAX : CALC_ERR_BRACKET, start);  /* inside brackets: a missing value (syntax); outside: a close bracket with no open one */
    return fail(p, CALC_ERR_SYNTAX, start);  /* anything else is not allowed here */
}

/* Reads a value with any number of + or - signs in front of it. */
static float parse_signed(Parser *p)
{
    uint8_t negative = 0;
    char c;
    float value;

    /* A loop, not recursion, so "-----5" cannot use up the stack. */
    while ((c = peek(p)) == '-' || c == '+') {  /* each minus flips the sign; a plus changes nothing */
        if (c == '-') negative = !negative;
        p->pos++;
    }
    value = parse_primary(p);  /* then the value itself */
    return negative ? -value : value;  /* apply the overall sign */
}

/* Handles * and /, which are worked out before + and -. */
static float parse_product(Parser *p)
{
    float value = parse_signed(p);  /* the first value */
    char op;

    /* Keep going while the next operator is * or /, left to right: 8/4*2 = 4. */
    while (p->status == CALC_OK && ((op = peek(p)) == '*' || op == '/')) {
        uint8_t op_pos = p->pos++;  /* remember where the operator is, then skip it */
        float right = parse_signed(p);  /* the value to its right */
        if (p->status != CALC_OK) break;  /* stop on an error */
        if (op == '/') {  /* division */
            if (right == 0.0f) return fail(p, CALC_ERR_DIV_ZERO, op_pos);  /* dividing by zero is an error, reported at the / */
            value = check_range(p, value / right, op_pos);
        } else {  /* multiplication */
            value = check_range(p, value * right, op_pos);
        }
    }
    return value;
}

/* Handles + and -, the last operations to be worked out. */
static float parse_sum(Parser *p)
{
    float value = parse_product(p);  /* the first term */
    char op;

    /* Keep going while the next operator is + or -, left to right: 8-3-2 = 3. */
    while (p->status == CALC_OK && ((op = peek(p)) == '+' || op == '-')) {
        uint8_t op_pos = p->pos++;  /* remember where the operator is, then skip it */
        float right = parse_product(p);  /* the term to its right */
        if (p->status != CALC_OK) break;  /* stop on an error */
        value = check_range(p, op == '+' ? value + right : value - right, op_pos);  /* add or subtract, checking for overflow */
    }
    return value;
}

/* Evaluates a whole expression, and checks that nothing is left over at the end. */
CalcStatus calc_evaluate(const char *text, float *value, uint8_t *position)
{
    Parser p;  /* a fresh parser for this expression */
    float result;

    /* Start at the beginning, with no brackets open and no error. */
    p.text = text;
    p.pos = 0;
    p.depth = 0;
    p.error_pos = 0;
    p.status = CALC_OK;

    result = parse_sum(&p);  /* the whole expression is one sum */
    /* Anything left over means the text kept going after the expression ended, e.g. 2 3 or 2+3). */
    if (p.status == CALC_OK && peek(&p) != '\0') {
        fail(&p, p.text[p.pos] == ')' ? CALC_ERR_BRACKET : CALC_ERR_SYNTAX, p.pos);
    }
    *position = p.error_pos;  /* 0 when there was no error */
    if (p.status == CALC_OK) *value = result;  /* the result is only written on success */
    return p.status;
}

/* ============================ Part 2: number to text ============================ */
/* ---- Number to text. printf("%f") is left out of the Arduino build by default. ---- */

/* Writes a whole number as text. Returns the number of characters. */
static uint8_t put_unsigned(uint32_t n, char *out)
{
    char reversed[10];  /* digits come out last digit first */
    uint8_t count = 0, i;

    /* Peel off digits from the right (do-while, so 0 still writes one 0). */
    do {
        reversed[count++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    for (i = 0; i < count; i++) out[i] = reversed[count - 1 - i];  /* copy them out in the right order */
    return count;
}

/* Rounds to the nearest whole number.
 * Adding 0.5f and truncating is wrong above 2^23, where floats have no halves. */
static uint32_t round_to_integer(float value)
{
    uint32_t n = (uint32_t)value;  /* the whole part (truncated) */

    return value - (float)n >= 0.5f ? n + 1 : n;  /* round up when the part after the point is 0.5 or more */
}

/* Returns fraction * power, rounded, without rounding on the way: in float maths
 * 1/3 came out as 0.3333334. The fraction is held as an exact 40-bit integer. */
static uint32_t scale_fraction(float fraction, uint64_t power)
{
    float    shifted = fraction * 1048576.0f;                 /* 2^20 */
    uint32_t high = (uint32_t)shifted;  /* the top 20 bits of the fraction */
    uint32_t low = (uint32_t)((shifted - (float)high) * 1048576.0f);  /* the next 20 bits */
    uint64_t fixed = ((uint64_t)high << 20) | low;  /* fraction x 2^40, as an exact integer */

    return (uint32_t)((fixed * power + ((uint64_t)1 << 39)) >> 40);  /* x power, + 0.5 (2^39) to round, / 2^40 */
}

/* Writes whole.fraction, where fraction has a fixed number of digits.
 * Trailing zeros are dropped but one decimal is always kept. */
static uint8_t put_decimal(uint32_t whole, uint32_t fraction, uint8_t places, char *out)
{
    uint8_t len = put_unsigned(whole, out);  /* the whole part */
    uint8_t i;

    out[len++] = '.';  /* always a decimal point */
    /* Fill in the fraction's digits from the right, so leading zeros are kept (5 in 3 places is 005). */
    for (i = places; i > 0; i--) {
        out[len + i - 1] = (char)('0' + fraction % 10);
        fraction /= 10;
    }
    len += places;  /* move past the fraction's digits */
    while (out[len - 1] == '0' && out[len - 2] != '.') len--;  /* drop trailing zeros, but keep one digit after the point */
    return len;
}

/* Turns a result into text, as an ordinary decimal or with an exponent. */
uint8_t calc_format(float value, char *out)
{
    uint8_t len = 0;  /* characters written so far */

    /* Negative: write the sign, then format the positive value. */
    if (value < 0.0f) {
        out[len++] = '-';
        value = -value;
    }

    if (value == 0.0f || (value >= 0.0001f && value < 16777216.0f)) {  /* zero, or 0.0001 up to 2^24: plain decimal */
        /* Ordinary range. Below 2^24 the whole part converts exactly. */
        uint32_t whole = (uint32_t)value;  /* digits before the point */
        float    fraction = value - (float)whole;  /* the part after the point */
        uint8_t  places = 7;  /* decimal places: 7 significant digits in all ... */
        uint64_t power = 10000000UL;  /* ... so 10^7 for the fraction when there is no whole part */
        uint32_t limit, scaled, n;  /* limit: 10^places, the size of a carry into the whole part */

        /* Each digit of the whole part uses one of the 7 significant digits: one fewer decimal place. */
        for (n = whole; n && places > 1; n /= 10) {
            places--;
            power /= 10;
        }
        limit = (uint32_t)power;
        if (whole == 0 && fraction > 0.0f) {       /* leading zeros are not significant */
            float probe = fraction;
            while (probe < 0.1f && places < 10) {  /* e.g. 0.004: two leading zeros, so two more places */
                probe *= 10.0f;
                places++;
                power *= 10;
            }
        }
        scaled = scale_fraction(fraction, power);  /* the fraction as a whole number of that many places */
        if (places <= 7 && scaled >= limit) {      /* e.g. 1.99999999 rounds up to 2 */
            scaled -= limit;
            whole++;
        }
        len += put_decimal(whole, scaled, places, out + len);  /* write whole.fraction */
    } else {  /* otherwise: with an exponent */
        /* Very large or very small: 6 significant digits and an exponent. */
        int8_t exponent = 0;
        uint32_t scaled;

        while (value >= 10.0f) { value /= 10.0f; exponent++; }  /* bring the value into 1 to 10, counting the exponent */
        while (value < 1.0f)   { value *= 10.0f; exponent--; }  /* (small values go the other way) */
        scaled = round_to_integer(value * 100000.0f);  /* 6 significant digits as a whole number: 1.23456 -> 123456 */
        if (scaled >= 1000000UL) {  /* rounding gave 10.00000: shift back to 1.00000 */
            scaled /= 10;
            exponent++;
        }
        len += put_decimal(scaled / 100000UL, scaled % 100000UL, 5, out + len);  /* write d.ddddd */
        out[len++] = 'e';  /* then the exponent */
        if (exponent < 0) {  /* negative exponent: write its sign */
            out[len++] = '-';
            exponent = -exponent;
        }
        len += put_unsigned((uint32_t)exponent, out + len);  /* the exponent's digits */
    }
    out[len] = '\0';  /* end the string */
    return len;
}
