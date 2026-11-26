#include "bsq.h"

int process_map(FILE *fp) {
	char *ln = NULL, e, o, f;
	size_t cap = 0;
	int n, r, w = -1, mx = 0, br = 0, bc = 0;
	int *dp = NULL;

	if (fscanf(fp, "%d%c%c%c", &n, &e, &o, &f) != 4 ||
		n <= 0 || e == o || e == f || o == f)
		return -1;
	getline(&ln, &cap, fp); free(ln); ln = NULL;
	char **map = malloc(n * sizeof(char *));

	for (r = 0; r < n; r++) {
		ln = NULL; cap = 0; int len = getline(&ln, &cap, fp);
		if (len > 0 && ln[len - 1] == 10) ln[--len] = 0;
		if (len <= 0) goto err;
		if (w == -1) dp = calloc((w = len) + 1, sizeof(int));
		if (len != w || !dp) goto err;
		map[r] = ln;

		for (int c = 0, pv = 0; c < w; c++) {
			if (ln[c] != e && ln[c] != o) goto err;
			int t = dp[c + 1];
			dp[c + 1] = ln[c] == o ? 0 : 1 + MN(dp[c], MN(dp[c + 1], pv));
			pv = t; if (dp[c + 1] > mx) { mx = dp[c + 1]; br = r; bc = c; }
		}
	}

	for (int i = br - mx + 1; i <= br; i++)
		for (int j = bc - mx + 1; j <= bc; j++) map[i][j] = f;
	for (int i = 0; i < n; i++) { fprintf(stdout, "%s\n", map[i]); free(map[i]); }
	free(dp); free(map); return 0;
err:
	for (int k = 0; k < r; k++) free(map[k]);
	free(ln); free(dp); free(map); return -1;
}

int main(int ac, char **av) {
	if (ac == 1) {
		if (process_map(stdin) < 0) fprintf(stderr, "map error\n");
	} else {
		for (int i = 1; i < ac; i++) {
			FILE *fp = fopen(av[i], "r");
			if (!fp || process_map(fp) < 0) fprintf(stderr, "map error\n");
			if (fp) fclose(fp);
			if (i < ac - 1) fprintf(stdout, "\n");
		}
	}
}
