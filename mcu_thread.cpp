#include "mcu_thread.h"
#include "adim_thread.h"
#include <iostream>
#include <cstring>
#include <sys/socket.h>  // 包含 recv 和 send 函数声明
#include <unistd.h>      // 包含 close 函数声明
McuThread::McuThread(int fd, const std::string &ip, uint16_t port, SqlConnect *db, AdminThread* admin_thread , CustomerThread* customer_thread)
    : client_fd_(fd), client_ip_(ip), client_port_(port), db_(db), running_(false), admin_thread_(admin_thread),customer_thread_(customer_thread)
    {}

McuThread::~McuThread()
{
    stop();
}

void McuThread::start()
{
    running_ = true;
    thread_ = std::thread(&McuThread::run, this);
}

void McuThread::stop()
{
    if (running_)
    {
        running_ = false;
        close(client_fd_);
        if (thread_.joinable())
        {
            thread_.join();
        }
    }
}

void McuThread::run()
{
   
    std::cout << "单片机设备连接: " << client_ip_ << ":" << client_port_ << std::endl;
    McuDevice mcu(db_ ,customer_thread_);
    admin_thread_->send_message("单片机已连接，开始接收数据");

    char buffer[1024];
    while (running_)
    {
        memset(buffer, 0, sizeof(buffer));
        ssize_t len = recv(client_fd_, buffer, sizeof(buffer) - 1, 0);

        if (len <= 0)
        {
            break;
        }

        std::string data(buffer, len);
        // 移除换行符
        if (!data.empty() && data.back() == '\n')
        {
            data.pop_back();
        }
    
        std::string response = mcu.process_data(data);
        admin_thread_->send_message(response);
    }

    std::cout << "单片机设备断开连接: " << client_ip_ << ":" << client_port_ << std::endl;
    close(client_fd_);
    running_ = false;
}

void McuThread::send_message(const std::string &msg)
{
    std::string data = msg + "\n";
    send(client_fd_, data.c_str(), data.size(), 0);
}
