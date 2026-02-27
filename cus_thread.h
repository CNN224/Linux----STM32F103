#ifndef CUS_THREAD_H
#define CUS_THREAD_H

#include "cus.h"
#include "sql_connect.h"
#include <thread>
#include <atomic>
#include <string>
#include <unistd.h>

class CustomerThread
{
public:
    CustomerThread(int fd, const std::string &ip, uint16_t port, SqlConnect *db);
    ~CustomerThread();

    // 启动线程
    void start();

    // 停止线程
    void stop();

    void send_message(const std::string &msg);
    
    // 检查线程是否在运行
    bool is_running() const { return running_; }

private:
    // 线程主函数
    void run();

    // 发送消息给客户端
    

    int client_fd_;             // 客户端套接字
    std::string client_ip_;     // 客户端IP
    uint16_t client_port_;      // 客户端端口
    SqlConnect *db_;            // 数据库连接
    std::thread thread_;        // 线程对象
    std::atomic<bool> running_; // 线程运行状态
};

#endif // CUS_THREAD_H