#include <stdlib.h>
#include <stdio.h>

void print(int *sub, int len) {
  for (int i = 0; i < len; i++) printf(i ? " %d" : "%d", sub[i]);
  printf("\n");
}

void solve(int *set, int *sub, int n, int i, int sublen, int sum, int target) {
  if (i == n) {
  if (sum == target) print(sub, sublen);
  return;
  }
  solve(set, sub, n, i + 1, sublen, sum, target);
  sub[sublen] = set[i];
  solve(set, sub, n, i + 1, sublen + 1, sum + set[i], target);
}

int main(int ac, char **av) {
  if (ac < 3) return 1;
  int target = atoi(av[1]), n = ac - 2, *set = NULL, *sub = NULL;
  if (n > 0) {
  set = malloc(sizeof(int) * n);
  sub = malloc(sizeof(int) * n);
  if (!set || !sub) return 1;
  for (int i = 0; i < n; i++) set[i] = atoi(av[i + 2]);
  }
  solve(set, sub, n, 0, 0, 0, target);
  free(set);
  free(sub);
  return 0;
}