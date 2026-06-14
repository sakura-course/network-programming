/**
 * @file health_monitor.c
 * @brief 健康监控进程：接收工作进程心跳，写入共享内存心跳计数
 */

#include "common.h"

/**
 * @brief 健康监控主函数：接收工作进程心跳，更新共享内存计数
 */
void health_monitor_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[1]);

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
