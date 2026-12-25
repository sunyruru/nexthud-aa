#include <stdio.h>
#include <string.h>
long carsim_getline(char *b, unsigned long n) {
  if (!fgets(b, (int)n, stdin)) return -1;
  b[strcspn(b, "\r\n")] = 0;
  return (long)strlen(b);
}
int pathmgr_symlink(const char *a, const char *b) { (void)a; (void)b; return -1; }
int pathmgr_unlink(const char *a) { (void)a; return -1; }
int spawnl(int m, const char *p, const char *a, ...) { (void)m; (void)p; (void)a; return -1; }
