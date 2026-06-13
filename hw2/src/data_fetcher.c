#include "common.h"

void data_fetcher_main(void)
{
    close(pipe_fa[0]); /* close read end */
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[DataFetcher %d] started\n", getpid());

    while (1)
    {
        sem_wait(sem);
        int running = shm->running;
        sem_post(sem);
        if (!running)
            break;

        /* read /proc/loadavg */
        FILE *fp = fopen("/proc/loadavg", "r");
        if (!fp)
        {
            sleep(1);
            continue;
        }
        float load1 = 0;
        fscanf(fp, "%f", &load1);
        fclose(fp);

        /* read memory info */
        long mem_total = 0, mem_avail = 0;
        fp = fopen("/proc/meminfo", "r");
        if (fp)
        {
            char line[256];
            while (fgets(line, sizeof(line), fp))
            {
                if (strncmp(line, "MemTotal:", 9) == 0)
                    sscanf(line + 9, "%ld", &mem_total);
                if (strncmp(line, "MemAvailable:", 13) == 0)
                    sscanf(line + 13, "%ld", &mem_avail);
            }
            fclose(fp);
        }

        float mem_used_pct = 0;
        if (mem_total > 0)
            mem_used_pct = 100.0f * (mem_total - mem_avail) / mem_total;

        char buf[PIPE_BUF];
        snprintf(buf, sizeof(buf), "%.2f %.2f\n", load1, mem_used_pct);
        write(pipe_fa[1], buf, strlen(buf));

        sleep(1);
    }

    close(pipe_fa[1]);
    printf("[DataFetcher %d] exiting\n", getpid());
}
