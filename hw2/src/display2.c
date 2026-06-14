/**
 * @file display2.c
 * @brief GUI 进程 2：阻塞读取告警管道，收到告警时通过 xmessage 弹窗
 */

#include "common.h"

/**
 * @brief GUI 告警主函数：阻塞读取告警管道，触发时弹出 xmessage 窗口
 */
void display2_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[1]);
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[Display2 %d] waiting for alarms...\n", getpid());

    while (1)
    {
        char msg[PIPE_BUF];
        memset(msg, 0, sizeof(msg));
        ssize_t n = read(pipe_ad2[0], msg, sizeof(msg) - 1);

        if (n <= 0)
            break;

        printf("[Display2 %d] ALARM: %s\n", getpid(), msg);

        pid_t pid = fork();
        if (pid == 0)
        {
            execlp("xmessage", "xmessage",
                   "-title", "System Alarm",
                   "-center",
                   "-buttons", "OK:0",
                   "-default", "OK",
                   msg,
                   (char *)NULL);
            _exit(EXIT_FAILURE);
        }
        waitpid(pid, NULL, 0);
    }

    close(pipe_ad2[0]);
    printf("[Display2 %d] exiting\n", getpid());
}
