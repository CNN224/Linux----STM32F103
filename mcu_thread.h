#ifndef MCU_THREAD_H
#define MCU_THREAD_H

#include "mcu.h"
#include "sql_connect.h"
#include <thread>
#include <atomic>
#include <string>
#include <unistd.h>

class AdminThread; 
class CustomerThread; 
class McuThread
{
public:
     McuThread(int fd, const std::string &ip, uint16_t port, SqlConnect *db, AdminThread* admin_thread,CustomerThread* customer_thread);
    ~McuThread();

    // 启动线程
    void start();

    // 停止线程
    void stop();

    // 检查线程是否在运行
    bool is_running() const { return running_; }

private:
    // 线程主函数
    void run();

    // 发送消息给设备
    void send_message(const std::string &msg);

    int client_fd_;             // 设备套接字
    std::string client_ip_;     // 设备IP
    uint16_t client_port_;      // 设备端口
    SqlConnect *db_;            // 数据库连接
    std::thread thread_;        // 线程对象
    std::atomic<bool> running_; // 线程运行状态
    AdminThread* admin_thread_;
    CustomerThread* customer_thread_; 
};

#endif // MCU_THREAD_H
