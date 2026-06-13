#include "common.h"

void health_monitor_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[1]); /* close write end */

    printf("[Health %d] started\n", getpid());

    int hb_count = 0;
    while (1)
    {
        char buf[32];
        ssize_t n = read(pipe_hb[0], buf, sizeof(buf) - 1);
        if (n <= 0)
            break;

        buf[n] = '\0';
        int worker_id = atoi(buf);

        sem_wait(sem);
        if (worker_id >= 0 && worker_id < NUM_WORKERS)
            shm->worker_heartbeat[worker_id]++;
        int running = shm->running;
        sem_post(sem);

        if (++hb_count % 10 == 0)
            printf("[Health %d] %d heartbeats received\n", getpid(), hb_count);

        if (!running)
            break;
    }

    close(pipe_hb[0]);
    printf("[Health %d] exiting\n", getpid());
}
