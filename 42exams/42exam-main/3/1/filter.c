#define _GNU_SOURCE
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int ac, char** av) {
  if (ac != 2 || !av[1][0]) return 1;

  char *res = NULL, buf[1024];
  int n, t = 0, len = strlen(av[1]);

  while((n = read(0, buf, 1024)) > 0){
    if(!(res = realloc(res, t + n + 1))) { perror("Error"); return 1; }
    memmove(res + t, buf, n);
    t += n;
    res[t] = 0;
  }
  if(n < 0) { perror("Error"); return 1; }

  char *c= res;
  while(c && (c = memmem(c, t - (c - res), av[1], len))){
    for(int i = 0; i < len; i++) c[i] = '*';
    c += len;
  }
  if(res) write(1, res, t);
  free(res);
  return 0;
}