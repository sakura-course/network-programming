#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 256

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <server_ip> <server_port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *server_ip = argv[1];
    int server_port = atoi(argv[2]);

    int service_time;
    printf("Enter requested service time (seconds): ");
    if (scanf("%d", &service_time) != 1 || service_time <= 0) {
        fprintf(stderr, "Invalid service time\n");
        exit(EXIT_FAILURE);
    }

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);

    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid server IP: %s\n", server_ip);
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    printf("[Client] Connected to %s:%d\n", server_ip, server_port);

    char buffer[BUFFER_SIZE];
    snprintf(buffer, sizeof(buffer), "%d\n", service_time);
    write(sock_fd, buffer, strlen(buffer));
    printf("[Client] Requested service time: %ds, waiting...\n", service_time);

    memset(buffer, 0, sizeof(buffer));
    ssize_t n = read(sock_fd, buffer, sizeof(buffer) - 1);

    if (n > 0) {
        printf("[Client] Server response: %s", buffer);
    } else {
        printf("[Client] Server closed connection\n");
    }

    close(sock_fd);
    return 0;
}
