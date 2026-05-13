#include "l7common.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#define BACKLOG 3
#define BUFF 267
#define MESS_SIZE 4
#define CCOUNT 20
#define MAX_CLIENTS 4
#define EMPTY -67

volatile sig_atomic_t do_work = 1;
void sigint_handler(int sig) { do_work = 0; }
typedef struct {
  int g;
  int p;

} gp_t;

void add_to_epoll(int epoll_fd, int fd) {
  struct epoll_event event;
  event.events = EPOLLIN;
  event.data.fd = fd;
  if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event))
    ERR("epoll_ctl");
}

void remove_from_epoll(int epoll_fd, int fd) {
  if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL))
    ERR("cpoll_ctl");
}
void broadcast_message(char *buff, ssize_t len, int sender_fd,
                       int clients_fd[MAX_CLIENTS]) {
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients_fd[i] == EMPTY)
      continue;
    int target_fd = clients_fd[i];

    if (target_fd != -1 && target_fd != sender_fd) {

      if (TEMP_FAILURE_RETRY(bulk_write(target_fd, buff, len)) < 0) {
        if (errno != EPIPE) {
          // ERR("bulk_write");
        }
      }
    }
  }
}

void dissconnect(int clinet_fd, int epoll_fd, int clients_fds[MAX_CLIENTS],
                 int *avilible) {
  remove_from_epoll(epoll_fd, clinet_fd);
  for (int i = 0; i < MAX_CLIENTS; i++)
    if (clients_fds[i] == clinet_fd)
      clients_fds[i] = EMPTY;
  if (TEMP_FAILURE_RETRY(close(clinet_fd)) < 0)
    ERR("close");
  (*avilible)++;
}

void dissconnect_all(int epoll_fd, int clients_fds[MAX_CLIENTS],
                     int *avilible) {
  for (int i = 0; i < MAX_CLIENTS; i++)
    if (clients_fds[i] != EMPTY)
      dissconnect(clients_fds[i], epoll_fd, clients_fds, avilible);
}
void new_connection(int server_fd, int epoll_fd, int clients_fds[MAX_CLIENTS],
                    int *avilible) {
  if (*avilible <= 0) {
    int temp_fd = accept(server_fd, NULL, NULL);
    if (temp_fd >= 0) {
      // fprintf(stderr, "Server is full\n");
      TEMP_FAILURE_RETRY(close(temp_fd));
    }
    return;
  }
  int nfd = add_new_client(server_fd);
  (*avilible)--;
  for (int i = 0; i < MAX_CLIENTS; i++)
    if (clients_fds[i] == EMPTY) {
      clients_fds[i] = nfd;
      break;
    }

  add_to_epoll(epoll_fd, nfd);
}

void handle_message(int client_fd, int epoll_fd, gp_t arr[CCOUNT],
                    int clients_fds[MAX_CLIENTS], int *avilible) {
  char buff[BUFF];
  int r_b;
  if ((r_b = TEMP_FAILURE_RETRY(read(client_fd, buff, CCOUNT))) < 0)
    ERR("read");
  if (r_b == 0) {
    dissconnect(client_fd, epoll_fd, clients_fds, avilible);
    return;
  } else {
    buff[r_b] = '\0';
    printf("%s", buff);
    char n;
    int num;
    int size = sscanf(buff, "%c%d", &n, &num);
    if (size != 2 || num < 1 || num > 20 || !(n == 'p' || n == 'g')) {
      dissconnect(client_fd, epoll_fd, clients_fds, avilible);
      return;
    }
    num--;
    if (n == 'p') {
      if (arr[num].p != 1) {
        arr[num].p = 1;
        arr[num].g = 0;
        broadcast_message(buff, r_b, client_fd, clients_fds);
      }

    } else {
      if (arr[num].p != 1) {
        arr[num].g = 1;
        arr[num].p = 0;
        broadcast_message(buff, r_b, client_fd, clients_fds);
      }
    }
  }
  // dissconnect(client_fd, epoll_fd);
}

void server(int16_t port) {

  sethandler(SIG_IGN, SIGPIPE);
  sethandler(sigint_handler, SIGINT);
  sigset_t mask, oldmask;
  sigemptyset(&mask);
  sigaddset(&mask, SIGINT);
  sigprocmask(SIG_BLOCK, &mask, &oldmask);
  int avilible = MAX_CLIENTS;
  int clients_fds[MAX_CLIENTS];
  for (int i = 0; i < MAX_CLIENTS; i++)
    clients_fds[i] = EMPTY;

  gp_t arr[CCOUNT];
  for (int i = 0; i < CCOUNT; i++) {
    arr[i].g = 1;
    arr[i].p = 0;
  }

  int epoll_fd = epoll_create1(0);
  if (epoll_fd < 0)
    ERR("epoll_create1");

  int server_fd = bind_tcp_socket(port, BACKLOG);
  int flags = fcntl(server_fd, F_GETFL) | O_NONBLOCK;
  fcntl(server_fd, F_SETFL, flags);

  add_to_epoll(epoll_fd, server_fd);
  while (do_work) {
    struct epoll_event current_event;
    if (epoll_pwait(epoll_fd, &current_event, 1, -1, &oldmask) <= 0) {
      if (errno == EINTR) {
        printf("SIGINT caught\n");
        break;
      } else {
        ERR("epoll_pwait");
      }
    }
    if (current_event.data.fd == server_fd)
      new_connection(server_fd, epoll_fd, clients_fds, &avilible);
    else
      handle_message(current_event.data.fd, epoll_fd, arr, clients_fds,
                     &avilible);
  }

  dissconnect_all(epoll_fd, clients_fds, &avilible);
  if (TEMP_FAILURE_RETRY(close(epoll_fd)) < 0)
    ERR("close server_fd");
  if (TEMP_FAILURE_RETRY(close(server_fd)) < 0)
    ERR("close server_fd");
}
int main(int argc, char **argv) {
  if (argc != 2)
    ERR("argc");
  int16_t port = atoi(argv[1]);
  server(port);

  return EXIT_SUCCESS;
}
