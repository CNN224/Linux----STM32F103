#ifndef MYSERVE_H
#define MYSERVE_H

#include "sql_connect.h"
#include "adim_thread.h"
#include "cus_thread.h"
#include "mcu_thread.h"
#include <vector>
#include <memory>
#include <mutex>
#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>

#endif

class Server
{
public:
    Server(uint16_t port, SqlConnect *db);
    ~Server();

    // 启动服务器
    void start();

    // 停止服务器
    void stop();

private:
    // 处理新连接
    void handle_new_connections();

    // 清理已结束的线程
    void cleanup_finished_threads();

    uint16_t port_;    // 服务器端口
    int listen_fd_;    // 监听套接字
    SqlConnect *db_;   // 数据库连接
    std::mutex mutex_; // 线程安全锁

    // 客户端线程列表
    std::vector<std::unique_ptr<AdminThread>> admin_threads_;
    std::vector<std::unique_ptr<CustomerThread>> customer_threads_;
    std::vector<std::unique_ptr<McuThread>> mcu_threads_;
};
#endif // MYSERVE_H
