/* Compares the TinkerCAD copy of the parser with the shared one.
 *
 * arduino/node_b/node_b.ino is a hand-written copy of shared/calc.c, so the two could
 * drift apart. This compiles the real sketch and gives both the same 1.5 million random
 * inputs. Every answer, error and error position must match.
 *
 *   make test-tinkercad */
extern "C" {
#include "calc.h"
}
#include "../arduino/node_b/node_b.ino"

#include <stdio.h>
#include <stdlib.h>

static long answers = 0, errors = 0, mismatches = 0;

static void compare(const char *text)
{
    float shared_value = 0.0f, sketch_value;
    uint8_t position = 0;
    CalcStatus status = calc_evaluate(text, &shared_value, &position);
    char shared_text[CALC_RESULT_SIZE] = "";
    bool same;

    strcpy(rxText, text);
    sketch_value = evaluate();
    same = status == parseError;
    if (status != CALC_OK) {
        errors++;
        same = same && position == parseErrorPos;
    } else if (same) {
        answers++;
        calc_format(shared_value, shared_text);
        formatAnswer(sketch_value);
        same = strcmp(shared_text, answer) == 0;
    }
    if (!same && mismatches++ < 10) {
        printf("DIFFERENT  %s\n  shared: status %d at %d, %s\n  sketch: status %d at %d, %s\n",
               text, status, position, shared_text, parseError, parseErrorPos, answer);
    }
}

/* Writes a random valid-looking expression. Returns its length. */
static int random_expression(char *out, int depth)
{
    int kind = rand() % 10, n;

    if (depth == 0 || kind < 4) {
        if (rand() % 3) return sprintf(out, "%d", rand() % 1000);
        return sprintf(out, "%d.%d", rand() % 1000, rand() % 10000);
    }
    if (kind < 6) {
        n = sprintf(out, kind == 4 ? "sqrt(" : "-(");
        n += random_expression(out + n, depth - 1);
        return n + sprintf(out + n, ")");
    }
    n = random_expression(out, depth - 1);
    out[n++] = "+-*/"[rand() % 4];
    return n + random_expression(out + n, depth - 1);
}

int main()
{
    const char characters[] = "0123456789..+-*/()sqrtSe  ";
    char text[4000];

    srand(1);
    for (long i = 0; i < 500000;) {                   /* expressions */
        if (random_expression(text, 4) > 80) continue;
        compare(text);
        i++;
    }
    for (long i = 0; i < 500000; i++) {               /* random characters, mostly mistakes */
        int length = 1 + rand() % 14;
        for (int j = 0; j < length; j++) text[j] = characters[rand() % (sizeof characters - 1)];
        text[length] = '\0';
        compare(text);
    }
    for (long i = 0; i < 500000; i++) {               /* very large and very small numbers */
        sprintf(text, "%d.%de%d", rand() % 10, rand() % 1000000, rand() % 90 - 45);
        compare(text);
    }
    printf("%ld answers and %ld errors compared, %ld different\n", answers, errors, mismatches);
    return mismatches != 0;
}
