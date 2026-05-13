override CFLAGS=-std=c17 -Wall -Wextra -Wshadow -Wvla -Wno-unused-parameter -Wno-unused-const-variable -g -O0 -fsanitize=address,undefined,leak

ifdef CI
override CFLAGS=-std=c17 -Wall -Wextra -Wshadow -Wvla -Werror -Wno-unused-parameter -Wno-unused-const-variable
endif

.PHONY: clean all

all: server client

server: server.c l7common.h
	$(CC) $(CFLAGS) -o server server.c

client: client.c l7common.h
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f server client
