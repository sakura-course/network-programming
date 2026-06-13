#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <time.h>
#include <errno.h>

#define SHM_KEY       0x12345678
#define SEM_NAME      "/hw2_semaphore"
#define LOG_FILE      "system.log"
#define NUM_WORKERS   5
#define CPU_THRESHOLD 0.01
#define PIPE_BUF      256

struct shared_data {
    float cpu_load;
    float mem_usage;
    int   alarm_active;
    int   worker_heartbeat[NUM_WORKERS];
    int   running;
};

/* global IPC handles, set by parent before fork */
extern struct shared_data *shm;
extern sem_t               *sem;
extern int                  pipe_fa[2];
extern int                  pipe_ad2[2];
extern int                  pipe_hb[2];

/* child entry points */
void data_fetcher_main(void);
void analyzer_main(void);
void logger_main(void);
void alarm_monitor_main(void);
void display1_main(void);
void display2_main(void);
void worker_main(int id);
void health_monitor_main(void);

#endif
