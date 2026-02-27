#include "myserve.h"
#include "sql_connect.h"
#include <iostream>
#include <csignal>
#include <atomic>

std::atomic<bool> g_server_running(true); // 全局变量，用于控制服务器运行状态

void signal_handler(int signal)
{
    std::cout << "\n收到信号" << signal << ",服务器准备退出" << std::endl;
    g_server_running = false;
    exit(0); 
}

int main()
{
    try
    {
        signal(SIGINT, signal_handler); // 注册信号处理函数
        signal(SIGTERM, signal_handler);
        signal(SIGTSTP, signal_handler);  

        SqlConnect db("127.0.0.1", "root", "123456", "supermarket", 3306);
        db.connect();

        Server server(8888, &db);
        server.start();
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "服务器启动失败: " << e.what() << std::endl;
        return 1;
    }
}