#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>

#define BACKLOG 10
#define BUFFER_SIZE 256

volatile sig_atomic_t concurrent_count = 0;

void sigchld_handler(int sig)
{
    int saved_errno = errno;
    pid_t pid;
    (void)sig;

    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0)
    {
        concurrent_count--;
        printf("[Server] Child process %d terminated, concurrent processes: %d\n",
               pid, (int)concurrent_count);
    }

    errno = saved_errno;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <IP> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *ip = argv[1];
    int port = atoi(argv[2]);

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int optval = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) <= 0)
    {
        fprintf(stderr, "Invalid IP address: %s\n", ip);
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(listen_fd, BACKLOG) < 0)
    {
        perror("listen");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigchld_handler;
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);

    printf("[Server] PID: %d, listening on %s:%d\n", getpid(), ip, port);

    while (1)
    {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &client_len);

        if (client_fd < 0)
        {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));

        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
            close(client_fd);
            continue;
        }

        if (pid == 0)
        {
            close(listen_fd);

            printf("[Child] PID: %d, client: %s:%d\n",
                   getpid(), client_ip, ntohs(client_addr.sin_port));

            char buffer[BUFFER_SIZE];
            memset(buffer, 0, sizeof(buffer));
            ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);

            if (n <= 0)
            {
                fprintf(stderr, "[Child %d] Failed to receive service time\n", getpid());
                close(client_fd);
                exit(EXIT_FAILURE);
            }

            int service_time = atoi(buffer);
            printf("[Child %d] Service time requested: %ds, running...\n",
                   getpid(), service_time);

            sleep((unsigned int)service_time);

            snprintf(buffer, sizeof(buffer), "DONE: served %ds\n", service_time);
            write(client_fd, buffer, strlen(buffer));

            printf("[Child %d] Service completed (%ds), exiting\n",
                   getpid(), service_time);

            close(client_fd);
            exit(EXIT_SUCCESS);
        }
        else
        {
            close(client_fd);
            concurrent_count++;
            printf("[Server] Forked child %d for %s:%d, concurrent processes: %d\n",
                   pid, client_ip, ntohs(client_addr.sin_port),
                   (int)concurrent_count);
        }
    }

    close(listen_fd);
    return 0;
}
