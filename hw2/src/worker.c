#include "common.h"

void worker_main(int id)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]); /* close read end */

    printf("[Worker%d %d] started\n", id, getpid());

    srand((unsigned int)(time(NULL) ^ (getpid() << id)));

    while (1)
    {
        sem_wait(sem);
        int running = shm->running;
        sem_post(sem);
        if (!running)
            break;

        char buf[32];
        snprintf(buf, sizeof(buf), "%d\n", id);
        write(pipe_hb[1], buf, strlen(buf));

        int t = 2 + rand() % 4;
        sleep((unsigned int)t);
    }

    close(pipe_hb[1]);
    printf("[Worker%d %d] exiting\n", id, getpid());
}
