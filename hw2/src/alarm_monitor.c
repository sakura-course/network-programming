#include "common.h"

void alarm_monitor_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]); /* close read end of alarm->display2 pipe */
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[Alarm %d] started, threshold=%.1f\n", getpid(), CPU_THRESHOLD);

    int tick = 0;
    while (1)
    {
        sem_wait(sem);
        int running = shm->running;
        float load = shm->cpu_load;
        shm->alarm_active = 0;
        sem_post(sem);

        if (!running)
            break;

        if (load > CPU_THRESHOLD && ++tick % 5 == 0)
        {
            sem_wait(sem);
            shm->alarm_active = 1;
            sem_post(sem);

            char msg[PIPE_BUF];
            snprintf(msg, sizeof(msg),
                     "WARNING: CPU load=%.2f exceeds threshold=%.1f",
                     load, CPU_THRESHOLD);
            write(pipe_ad2[1], msg, strlen(msg));
            printf("[Alarm %d] *** ALARM *** %s\n", getpid(), msg);
        }

        sleep(1);
    }

    close(pipe_ad2[1]);
    printf("[Alarm %d] exiting\n", getpid());
}
