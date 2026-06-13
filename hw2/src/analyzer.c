#include "common.h"

void analyzer_main(void)
{
    close(pipe_fa[1]); /* close write end */
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[Analyzer %d] started\n", getpid());

    int tick = 0;
    while (1)
    {
        char buf[PIPE_BUF];
        ssize_t n = read(pipe_fa[0], buf, sizeof(buf) - 1);
        if (n <= 0)
            break;

        buf[n] = '\0';
        float load, mem;
        sscanf(buf, "%f %f", &load, &mem);

        sem_wait(sem);
        shm->cpu_load = load;
        shm->mem_usage = mem;
        int running = shm->running;
        sem_post(sem);

        if (++tick % 5 == 0)
            printf("[Analyzer %d] load=%.2f mem=%.1f%%\n", getpid(), load, mem);

        if (!running)
            break;
    }

    close(pipe_fa[0]);
    printf("[Analyzer %d] exiting\n", getpid());
}
