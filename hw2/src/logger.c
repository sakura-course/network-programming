/**
 * @file logger.c
 * @brief 日志进程：周期从共享内存读取系统数据和工作进程心跳，写入日志文件
 */

#include "common.h"

/**
 * @brief 日志主函数：周期读取共享内存数据，写入日志文件
 */
void logger_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[Logger %d] started\n", getpid());

    FILE *log_fp = fopen(LOG_FILE, "w");
    if (!log_fp)
    {
        perror("fopen log");
        return;
    }

    while (1)
    {
        sem_wait(sem);
        int running = shm->running;
        float load = shm->cpu_load;
        float mem = shm->mem_usage;
        sem_post(sem);

        if (!running)
            break;

        time_t now = time(NULL);
        char *ts = ctime(&now);
        ts[strlen(ts) - 1] = '\0';

        fprintf(log_fp, "[%s] CPU_load=%.2f  MEM_used=%.1f%%", ts, load, mem);
        for (int i = 0; i < NUM_WORKERS; i++)
        {
            sem_wait(sem);
            int hb = shm->worker_heartbeat[i];
            sem_post(sem);
            fprintf(log_fp, "  W%d_hb=%d", i, hb);
        }
        fprintf(log_fp, "\n");
        fflush(log_fp);

        sleep(2);
    }

    fclose(log_fp);
    printf("[Logger %d] exiting\n", getpid());
}
