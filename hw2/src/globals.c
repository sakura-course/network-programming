#include "common.h"

/* global IPC handles */
struct shared_data *shm = NULL;
sem_t              *sem  = SEM_FAILED;
int                 pipe_fa[2];   /* fetcher -> analyzer  */
int                 pipe_ad2[2];  /* alarm   -> display2  */
int                 pipe_hb[2];   /* workers -> health    */
