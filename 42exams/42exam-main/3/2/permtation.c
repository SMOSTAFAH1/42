#include <stdio.h>
#include <unistd.h>

void ft_swap(char *a, char *b) {
  char t = *a;
  *a = *b;
  *b = t;
}

void sort(char *str) {
  int j, i = -1;
  while (str[++i]) {
    j = i;
    while (str[++j]) if (str[i] > str[j]) ft_swap(str + i, str + j);
  }
}

void perm(char *str, int pos) {
  if (!str[pos]) puts(str);
  for (int i = pos; str[i]; i++) {
    sort(str + pos);
    ft_swap(str + pos, str + i);
    perm(str, pos + 1);
  }
}

int main(int ac, char **av) {
  if (ac != 2 || !av[1]) return 1;
  perm(av[1], 0);
}