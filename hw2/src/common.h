/**
 * @file common.h
 * @brief 共享数据结构、IPC 句柄、常量定义和子进程入口声明
 */

#ifndef HW2_SRC_COMMON_H_
#define HW2_SRC_COMMON_H_

#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/** System V 共享内存键值 */
#define SHM_KEY 0x12345678
/** POSIX 信号量名称 */
#define SEM_NAME "/hw2_semaphore"
/** 日志文件名 */
#define LOG_FILE "system.log"
/** 模拟工作进程数量 */
#define NUM_WORKERS 5
/** 告警阈值（负载均值） */
#define CPU_THRESHOLD 0.01
/** 管道缓冲区大小 */
#define PIPE_BUF 256

/**
 * @brief 共享内存数据结构
 */
struct shared_data
{
    /** CPU 1 分钟负载均值 */
    float cpu_load;
    /** 内存使用百分比 */
    float mem_usage;
    /** 告警标志：0 正常，1 告警 */
    int alarm_active;
    /** 各工作进程的心跳计数 */
    int worker_heartbeat[NUM_WORKERS];
    /** 全局运行标志：0 时所有进程退出 */
    int running;
};

/** 共享内存指针（父进程初始化后 fork 继承） */
extern struct shared_data *shm;
/** POSIX 信号量（保护共享内存互斥访问） */
extern sem_t *sem;
/** 管道：数据采集 → 数据分析 */
extern int pipe_fa[2];
/** 管道：告警 → GUI 弹窗 */
extern int pipe_ad2[2];
/** 管道：工作进程 → 健康监控 */
extern int pipe_hb[2];

void data_fetcher_main(void);
void analyzer_main(void);
void logger_main(void);
void alarm_monitor_main(void);
void display1_main(void);
void display2_main(void);
void worker_main(int id);
void health_monitor_main(void);

#endif // HW2_SRC_COMMON_H_
