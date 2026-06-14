/**
 * @file main.c
 * @brief 程序入口，根据命令行参数分发到不同角色函数
 */

#include "common.h"

/**
 * @brief 打印使用说明
 *
 * @param prog 程序名
 */
static void usage(const char *prog)
{
    fprintf(stderr, "Usage: %s <role> [args...]\n", prog);
    fprintf(stderr, "Roles: parent data_fetcher analyzer logger alarm\n");
    fprintf(stderr, "       display1 display2 worker health\n");
    exit(EXIT_FAILURE);
}

/**
 * @brief 主函数，根据 argv[1] 分派到对应子进程入口
 *
 * @param argc 参数数量
 * @param argv 角色名及可选的 worker ID
 * @return 程序退出码
 */
int main(int argc, char *argv[])
{
    if (argc < 2)
        usage(argv[0]);

    if (strcmp(argv[1], "parent") == 0)
    {
        extern void parent_main(void);
        parent_main();
    }
    else if (strcmp(argv[1], "data_fetcher") == 0)
    {
        data_fetcher_main();
    }
    else if (strcmp(argv[1], "analyzer") == 0)
    {
        analyzer_main();
    }
    else if (strcmp(argv[1], "logger") == 0)
    {
        logger_main();
    }
    else if (strcmp(argv[1], "alarm") == 0)
    {
        alarm_monitor_main();
    }
    else if (strcmp(argv[1], "display1") == 0)
    {
        display1_main();
    }
    else if (strcmp(argv[1], "display2") == 0)
    {
        display2_main();
    }
    else if (strcmp(argv[1], "worker") == 0)
    {
        if (argc != 3)
            usage(argv[0]);
        worker_main(atoi(argv[2]));
    }
    else if (strcmp(argv[1], "health") == 0)
    {
        health_monitor_main();
    }
    else
    {
        usage(argv[0]);
    }

    return 0;
}
