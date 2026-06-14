/**
 * @file globals.c
 * @brief 全局 IPC 句柄定义，父进程初始化后各子进程通过 fork 继承
 */

#include "common.h"

struct shared_data *shm = NULL;
sem_t *sem = SEM_FAILED;
int pipe_fa[2];
int pipe_ad2[2];
int pipe_hb[2];
