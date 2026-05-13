#include "w7-common.h"
#define BACKLOG 3
#define BUFF 267

void usage(char* name)
{
    fprintf(stderr, "USAGE: %s port\n", name);
    exit(EXIT_FAILURE);
}
void add_to_epoll(int epoll_fd, int fd)
{
    struct epoll_event event;
    event.events = EPOLLIN;
    event.data.fd = fd;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event))
        ERR("epoll_ctl");
}

void remove_from_epoll(int epoll_fd, int fd)
{
    if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL))
        ERR("cpoll_ctl");
}

void new_connection(int server_fd, int epoll_fd)
{
    int nfd = add_new_client(server_fd);

    char msg[] = "Welcome, elector!";
    if (bulk_write(nfd, msg, strlen(msg)) < 0)
    {
        if (errno != EPIPE)
            ERR("write");
        if (close(nfd))
            ERR("close");
        return;
    }
    add_to_epoll(epoll_fd, nfd);
}
void disconnect_client(int epoll_fd, int fd)
{
    remove_from_epoll(epoll_fd, fd);
    if (close(fd))
        ERR("close");
}

void handle_message(int client_fd, int epoll_fd)
{
    char buff[BUFF];
    size_t byte_r;
    if ((byte_r = TEMP_FAILURE_RETRY(read(client_fd, buff, BUFF))) < 0)
        ERR("bulk_r");
    if (byte_r == 0)
    {
        disconnect_client(epoll_fd, client_fd);
        return;
    }
    printf("%s\n", buff);
    //disconnect_client(epoll_fd, client_fd);
}

void server(int16_t port)
{
    int epoll_fd = epoll_create1(0);
    if (epoll_fd < 0)
        ERR("epoll_create1");

    int server_fd = bind_tcp_socket(port, BACKLOG);
    int flags = fcntl(server_fd, F_GETFL) | O_NONBLOCK;
    fcntl(server_fd, F_SETFL, flags);

    add_to_epoll(epoll_fd, server_fd);
    while (1)
    {
        struct epoll_event current_event;
        if (epoll_pwait(epoll_fd, &current_event, 1, -1, NULL) <= 0)
            ERR("epoll_wait");
        if (current_event.data.fd == server_fd)
            new_connection(server_fd, epoll_fd);
        else
            handle_message(current_event.data.fd, epoll_fd);
    }

    if (TEMP_FAILURE_RETRY(close(server_fd)) < 0)
        ERR("close server_fd");
}

int main(int argc, char** argv)
{
    if (argc != 2)
        usage(argv[0]);
    int16_t port = (int16_t)atoi(argv[1]);
    server(port);
    return EXIT_SUCCESS;
}
