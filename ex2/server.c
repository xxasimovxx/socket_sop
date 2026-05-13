#include "l7common.h"
#include <netinet/in.h>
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
volatile sig_atomic_t do_work = 1;

void sigint_handler(int sig) { do_work = 0; }
void usage(char *name) {
  fprintf(stderr, "USAGE: %s port\n", name);
  exit(EXIT_FAILURE);
}

int16_t calculate_digit_sum(const char *str, ssize_t len) {
  int16_t sum = 0;
  for (ssize_t i = 0; i < len; ++i) {
    if (str[i] >= '0' && str[i] <= '9') {
      sum += str[i] - '0';
    }
  }
  return sum;
}

int main(int argc, char **argv) {
  if (argc != 2)
    usage(argv[0]);

  if (sethandler(SIG_IGN, SIGPIPE))
    ERR("Seting SIGPIPE:");
  if (sethandler(sigint_handler, SIGINT) < 0)
    ERR("sethandler");
  uint16_t port = (uint16_t)atoi(argv[1]);

  int server_fd = bind_tcp_socket(port, BACKLOG);
  if (server_fd < 0)
    ERR("server_fd");

  char buff[BUFF];
  ssize_t read_b;
  int max = 0;

  while (do_work) {
    int client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0) {
      if (errno == EINTR)
        continue;
      ERR("accept");
    }

    read_b = TEMP_FAILURE_RETRY(read(client_fd, buff, BUFF));
    if (read_b < 0)
      ERR("read");
    else if (read_b > 0) {
      int16_t num = calculate_digit_sum(buff, read_b);
      max = MAX(num, max);
      num = htons(num);

      if (bulk_write(client_fd, (char *)&num, sizeof(int16_t)) < 0)
        ERR("bulk_write");
    } else
      fprintf(stderr, "client disconected\n");

    if (TEMP_FAILURE_RETRY(close(client_fd)) < 0)
      ERR("close client_fd");
  }
  printf("Max value : %d\n", max);
  if (TEMP_FAILURE_RETRY(close(server_fd)) < 0)
    ERR("close server_fd");

  return EXIT_SUCCESS;
}
