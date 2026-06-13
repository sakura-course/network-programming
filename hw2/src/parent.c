#include "common.h"

static void sig_handler(int sig)
{
    (void)sig;
    if (shm)
    {
        sem_wait(sem);
        shm->running = 0;
        sem_post(sem);
    }
}

static void init_ipc(void)
{
    int shm_id = shmget(SHM_KEY, sizeof(struct shared_data), IPC_CREAT | 0666);
    if (shm_id < 0)
    {
        perror("shmget");
        exit(EXIT_FAILURE);
    }

    shm = (struct shared_data *)shmat(shm_id, NULL, 0);
    if (shm == (void *)-1)
    {
        perror("shmat");
        exit(EXIT_FAILURE);
    }

    memset(shm, 0, sizeof(*shm));
    shm->running = 1;

    sem_unlink(SEM_NAME);
    sem = sem_open(SEM_NAME, O_CREAT | O_EXCL, 0666, 1);
    if (sem == SEM_FAILED)
    {
        perror("sem_open");
        exit(EXIT_FAILURE);
    }

    if (pipe(pipe_fa) < 0)
    {
        perror("pipe fa");
        exit(EXIT_FAILURE);
    }
    if (pipe(pipe_ad2) < 0)
    {
        perror("pipe ad2");
        exit(EXIT_FAILURE);
    }
    if (pipe(pipe_hb) < 0)
    {
        perror("pipe hb");
        exit(EXIT_FAILURE);
    }
}

static void cleanup_ipc(void)
{
    sem_close(sem);
    sem_unlink(SEM_NAME);
    shmdt(shm);
    shmctl(shmget(SHM_KEY, 0, 0), IPC_RMID, NULL);
}

static int spawn(void (*fn)(void))
{
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return -1;
    }
    if (pid == 0)
    {
        fn();
        exit(EXIT_SUCCESS);
    }
    return pid;
}

static int spawn_worker(int id)
{
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return -1;
    }
    if (pid == 0)
    {
        worker_main(id);
        exit(EXIT_SUCCESS);
    }
    return pid;
}

void parent_main(void)
{
    pid_t pids[12];
    int idx = 0;

    init_ipc();

    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    printf("[Parent] PID=%d  IPC initialized\n", getpid());
    printf("[Parent] Spawning children...\n");

    pids[idx++] = spawn(data_fetcher_main);
    pids[idx++] = spawn(analyzer_main);
    pids[idx++] = spawn(logger_main);
    pids[idx++] = spawn(alarm_monitor_main);
    pids[idx++] = spawn(display1_main);
    pids[idx++] = spawn(display2_main);
    for (int i = 0; i < NUM_WORKERS; i++)
        pids[idx++] = spawn_worker(i);
    pids[idx++] = spawn(health_monitor_main);

    printf("[Parent] All %d children spawned. Press Ctrl+C to stop.\n", idx);

    /* parent must close all pipe ends so child reads get EOF */
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[0]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    for (int i = 0; i < idx; i++)
    {
        pid_t w;
        while ((w = waitpid(pids[i], NULL, 0)) < 0)
        {
            if (errno == EINTR)
                continue;
            break;
        }
    }

    cleanup_ipc();
    printf("[Parent] All children exited, IPC cleaned up.\n");
}
