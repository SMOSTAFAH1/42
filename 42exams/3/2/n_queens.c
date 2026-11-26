#include <stdlib.h>
#include <stdio.h>

int ft_abs(int n) {
  return (n < 0) ? -n : n;
}

int safe(int *col, int row, int c) {
  for (int i = 0; i < c; i++) if(col[i] == row || ft_abs(col[i] - row) == ft_abs(i - c)) return 0;
  return 1;
}

void solve(int *col, int n, int c) {
  if (c == n) {
    for (int i = 0; i < n; i++) fprintf(stdout, i ? " %d" : "%d", col[i]);
    fprintf(stdout, "\n"); return;
  }
  for (int row = 0; row < n; row++) {
    if (safe(col, row, c)) {
      col[c] = row;
      solve(col, n, c + 1);
    }
  } 
}

int main(int ac, char **av) {
  if (ac != 2) return 1;
  int n = atoi(av[1]);
  if(n <= 0) return 0;
  int *col = malloc(sizeof(int) * n);
  if(!col) return 1;
  solve(col, n, 0);
  free(col);
  return 0;
}