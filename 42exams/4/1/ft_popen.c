#include <stdlib.h>
#include <unistd.h>

int ft_popen(const char *file, char *const argv[], char type) {
	int fd[2], r = (type == 'r');
	
	if (!file || !argv || (type != 'r' && type != 'w') || pipe(fd) == -1) return -1;
	pid_t pid = fork();
	if (pid == -1) {
		close(fd[0]);
		close(fd[1]);
		return -1;
	}
	if (pid == 0) {
		dup2(fd[r], r);
		close(fd[0]);
		close(fd[1]);
		execvp(file, argv);
		exit(1);
	}
	close(fd[r]);
	return fd[!r];
}