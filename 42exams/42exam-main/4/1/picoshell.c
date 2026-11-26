#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int	picoshell(char **cmds[]) {
	int fd[2], in = -1;

	for (int i = 0; cmds[i]; i++) {
		if (cmds[i + 1] && pipe(fd) == -1) {
			if (in != -1) close(in);
			return 1;
		}
		pid_t pid = fork();
		if (pid == -1) {
			if (in != -1) close(in);
			if (cmds[i + 1]) {
				close(fd[0]);
				close(fd[1]);
			}
			return 1;
		}
		if (pid == 0) {
			if (in != -1) { dup2(in, 0); close(in); }
			if (cmds[i + 1]) {
				close(fd[0]);
				dup2(fd[1], 1);
				close(fd[1]);
			}
			execvp(cmds[i][0], cmds[i]);
			exit(1);
		}
		if (in != -1) close(in);
		if (cmds[i + 1]) {
			close(fd[1]);
			in = fd[0];
		}
	}
	while (wait(NULL) > 0);
	return 0;
}