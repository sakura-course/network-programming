#include "common.h"

void display2_main(void)
{
    close(pipe_fa[0]);
    close(pipe_fa[1]);
    close(pipe_ad2[1]); /* close write end */
    close(pipe_hb[0]);
    close(pipe_hb[1]);

    printf("[Display2 %d] waiting for alarms...\n", getpid());

    /* startup popup: prove GUI process is alive */
    {
        pid_t pid = fork();
        if (pid == 0) {
            execlp("xmessage", "xmessage",
                   "-title", "System Alarm (Display2)",
                   "-center",
                   "Alarm Monitor started.\nMonitoring CPU load...",
                   (char *)NULL);
            _exit(EXIT_FAILURE);
        }
    }

    while (1) {
        char msg[PIPE_BUF];
        memset(msg, 0, sizeof(msg));
        ssize_t n = read(pipe_ad2[0], msg, sizeof(msg) - 1);

        if (n <= 0) break;

        printf("[Display2 %d] ALARM: %s\n", getpid(), msg);

        pid_t pid = fork();
        if (pid == 0) {
            execlp("xmessage", "xmessage",
                   "-title", "System Alarm",
                   "-center",
                   "-buttons", "OK:0",
                   "-default", "OK",
                   msg,
                   (char *)NULL);
            _exit(EXIT_FAILURE);
        }
    }

    close(pipe_ad2[0]);
    printf("[Display2 %d] exiting\n", getpid());
}
