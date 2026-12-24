/* The C library refers to these file functions even though nothing here uses files. */
#include <sys/stat.h>

/* Would close a file. Always reports failure. */
int _close(int file)                         { (void)file; return -1; }
/* Would move to a position in a file. Does nothing. */
int _lseek(int file, int offset, int whence) { (void)file; (void)offset; (void)whence; return 0; }
/* Would read from a file. Always returns no data. */
int _read(int file, char *data, int length)  { (void)file; (void)data; (void)length; return 0; }
/* Would write to a file. Discards the data and reports success. */
int _write(int file, char *data, int length) { (void)file; (void)data; return length; }
/* Would describe a file. Reports a simple character device, such as a terminal. */
int _fstat(int file, struct stat *info)      { (void)file; info->st_mode = S_IFCHR; return 0; }
/* Would check for a terminal. Always says yes. */
int _isatty(int file)                        { (void)file; return 1; }
