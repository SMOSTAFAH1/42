#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>

int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

char *str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

int		sockfd, maxfd, next_id, ids[1024];
char	*bufs[1024], rbuf[4096], tmp[64];
fd_set	all, rd;

void fatal() {
	write(2, "Fatal error\n", 12);
	exit(1);
}

void send_all(int from, char *s) {
	for (int fd = 0; fd <= maxfd; fd++)
		if (fd != from && fd != sockfd && FD_ISSET(fd, &all))
			send(fd, s, strlen(s), MSG_NOSIGNAL);
}

int main(int ac, char **av) {
	int n, connfd;
	socklen_t len;
	struct sockaddr_in servaddr, cli; 
	char *msg;

	if (ac != 2) {
		write(2, "Wrong number of arguments\n", 26);
		exit(1);
	}
	sockfd = socket(AF_INET, SOCK_STREAM, 0); 
	if (sockfd == -1) fatal();
	bzero(&servaddr, sizeof(servaddr)); 

	servaddr.sin_family = AF_INET; 
	servaddr.sin_addr.s_addr = htonl(2130706433); //127.0.0.1
	servaddr.sin_port = htons(atoi(av[1])); 

	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0 || listen(sockfd, 10) != 0)
		fatal();
	FD_SET(sockfd, &all);
	maxfd = sockfd;
	len = sizeof(cli);
	while (1) {
		rd = all;
		if (select(maxfd + 1, &rd, 0, 0, 0) < 0) continue;
		for (int fd = 0; fd <= maxfd; fd++) {
			if (!FD_ISSET(fd, &rd)) continue;
			if (fd == sockfd) {
				connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
				if (connfd < 0) continue;
				if (connfd > maxfd) maxfd = connfd;
				FD_SET(connfd, &all);
				ids[connfd] = next_id++;
				sprintf(tmp, "server: client %d just arrived\n", ids[connfd]);
				send_all(connfd, tmp);
			}
			else if ((n = recv(fd, rbuf, sizeof(rbuf) - 1, 0)) <= 0) {
				sprintf(tmp, "server: client %d just left\n", ids[fd]);
				send_all(fd, tmp);
				FD_CLR(fd, &all);
				free(bufs[fd]);
				bufs[fd] = 0;
				close(fd);
			}
			else {
				rbuf[n] = 0;
				if (!(bufs[fd] = str_join(bufs[fd], rbuf))) fatal();
				while ((n = extract_message(&bufs[fd], &msg)) == 1) {
					sprintf(tmp, "client %d: ", ids[fd]);
					send_all(fd, tmp);
					send_all(fd, msg);
					free(msg);
				}
				if (n < 0) fatal();
			}
		}
	}
}
