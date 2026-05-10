#include "l7common.h"
#include <sys/types.h>

#define _GNU_SOURCE
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/param.h>
#include <sys/wait.h>
#include <unistd.h>

#define BACKLOG 2
#define BUFF 267

void usage(char *name) {
  fprintf(stderr, "USAGE: %s port\n", name);
  exit(EXIT_FAILURE);
}

int main(int argc, char **argv) {
  if (argc != 2)
    usage(argv[0]);

  uint16_t port = (uint16_t)atoi(argv[1]);

  int server_fd = bind_tcp_socket(port, BACKLOG);
  if (server_fd < 0)
    ERR("server_fd");

  int client_fd = add_new_client(server_fd);
  if (client_fd < 0)
    ERR("client_fd");

  char buff[BUFF];
  ssize_t read;

  while ((read = TEMP_FAILURE_RETRY(bulk_read(client_fd, buff, BUFF))) > 0) {
    if (bulk_write(STDOUT_FILENO, buff, read) < 0)
      ERR("bulk_write");
  }
  if (read < 0)
    ERR("read");

  if (TEMP_FAILURE_RETRY(close(client_fd)) < 0)
    ERR("close client_fd");
  if (TEMP_FAILURE_RETRY(close(server_fd)) < 0)
    ERR("close server_fd");

  return EXIT_SUCCESS;
}
