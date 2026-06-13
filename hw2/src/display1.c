#include "common.h"

void display1_main(void)
{
    close(pipe_fa[0]); close(pipe_fa[1]);
    close(pipe_ad2[0]); close(pipe_ad2[1]);
    close(pipe_hb[0]); close(pipe_hb[1]);

    printf("[Display1 %d] GUI dashboard started\n", getpid());

    pid_t xmsg_pid = 0;

    while (1) {
        sem_wait(sem);
        int running = shm->running;
        float load = shm->cpu_load;
        float mem  = shm->mem_usage;
        sem_post(sem);

        if (!running) break;

        char msg[PIPE_BUF];
        snprintf(msg, sizeof(msg),
                 "=== System Monitor ===\n"
                 "CPU Load: %.2f\n"
                 "Memory Usage: %.1f%%\n"
                 "Workers: %d active",
                 load, mem, NUM_WORKERS);

        if (xmsg_pid > 0) kill(xmsg_pid, SIGTERM);

        pid_t pid = fork();
        if (pid == 0) {
            execlp("xmessage", "xmessage",
                   "-title", "System Monitor (Display1)",
                   "-center",
                   msg,
                   (char *)NULL);
            _exit(EXIT_FAILURE);
        }
        xmsg_pid = pid;

        sleep(2);
    }

    if (xmsg_pid > 0) kill(xmsg_pid, SIGTERM);
    printf("[Display1 %d] exiting\n", getpid());
}

