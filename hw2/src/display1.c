/**
 * @file display1.c
 * @brief GUI 进程 1：从共享内存读取系统数据，通过 xmessage 弹窗实时显示
 */

#include "common.h"

/**
 * @brief GUI 面板主函数：循环读取共享内存，通过 xmessage 实时显示
 */
void display1_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[Display1 %d] GUI dashboard started\n", getpid());

    while (1)
    {
        sem_wait(sem);
        int running = shm->running;
        float load = shm->cpu_load;
        float mem = shm->mem_usage;
        sem_post(sem);

        if (!running)
            break;

        char msg[PIPE_BUF];
        snprintf(msg, sizeof(msg),
                 "=== System Monitor ===\n"
                 "CPU Load: %.2f\n"
                 "Memory Usage: %.1f%%\n"
                 "Workers: %d active",
                 load, mem, NUM_WORKERS);

        pid_t pid = fork();
        if (pid == 0)
        {
            execlp("xmessage", "xmessage",
                   "-title", "System Monitor (Display1)",
                   "-center",
                   msg,
                   (char *)NULL);
            _exit(EXIT_FAILURE);
        }
        waitpid(pid, NULL, 0);
    }

    printf("[Display1 %d] exiting\n", getpid());
}
