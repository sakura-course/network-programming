CC = gcc
CFLAGS = -Wall -Wextra -g
SRCDIR = src
BUILDDIR = build

.PHONY: list server client clean test-server test-clients

list:
	@echo "=== All targets ==="
	@echo "list:         show this help message"
	@echo "server:       build the server executable"
	@echo "client:       build the client executable"
	@echo "clean:        remove built executables"
	@echo "test-server:  start server on 127.0.0.1:8888"
	@echo "test-clients: launch 10 clients in parallel"

server: $(SRCDIR)/server.c
	@mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -o $(BUILDDIR)/server $(SRCDIR)/server.c

client: $(SRCDIR)/client.c
	@mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -o $(BUILDDIR)/client $(SRCDIR)/client.c

clean:
	rm -rf $(BUILDDIR)

test-server: server
	@echo "=== Server listening on 127.0.0.1:8888 ==="
	$(BUILDDIR)/server 127.0.0.1 8888

test-clients: client
	@echo "=== Launching 10 clients ==="
	@for i in 1 2 3 4 5 6 7 8 9 10; do \
		echo "$$((i + 2))" | $(BUILDDIR)/client 127.0.0.1 8888 & \
	done; \
	wait;
	@echo "=== All clients finished ==="
