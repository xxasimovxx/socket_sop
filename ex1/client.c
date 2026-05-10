#include "l7common.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#define BUFF 267

int main(int argc, char **argv) {
  if (argc != 3)
    ERR("argc");
  int socket_fd = connect_tcp_socket(argv[1], argv[2]);
  char buff[BUFF];
  int length = snprintf(buff, BUFF, "%d\n", getpid());

  if (TEMP_FAILURE_RETRY(bulk_write(socket_fd, buff, length)) < 0)
    ERR("bulk_write");

  if (TEMP_FAILURE_RETRY(close(socket_fd)) < 0)
    ERR("close");

  return EXIT_SUCCESS;
}
