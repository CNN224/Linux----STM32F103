#include "cus_thread.h"
#include <iostream>
#include <cstring>
#include<sys/socket.h> 
CustomerThread::CustomerThread(int fd, const std::string &ip, uint16_t port, SqlConnect *db)
    : client_fd_(fd), client_ip_(ip), client_port_(port), db_(db), running_(false) {}

CustomerThread::~CustomerThread()
{
    stop();
}
void CustomerThread::start()
{
    running_ = true;
    thread_ = std::thread(&CustomerThread::run, this);
}
void CustomerThread::stop()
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

void CustomerThread::run()
{
    std::cout << "客户客户端连接: " << client_ip_ << ":" << client_port_ << std::endl;
    Customer customer(db_);
    send_message("客户客户端已连接，输入help查看命令");

    char buffer[1024];
    while (running_)
    {
        memset(buffer, 0, sizeof(buffer));
        ssize_t len = recv(client_fd_, buffer, sizeof(buffer) - 1, 0);

        if (len <= 0)
        {
            break;
        }
        std::string command(buffer, len);
        // 移除换行符
        if (!command.empty() && command.back() == '\n')
        {
            command.pop_back();
        }

        std::string response = customer.process_command(command);
        send_message(response);
    }

    std::cout << "客户客户端断开连接: " << client_ip_ << ":" << client_port_ << std::endl;
    close(client_fd_);
    running_ = false;
}

void CustomerThread::send_message(const std::string &msg)
{
    std::string data = msg + "\n";
    send(client_fd_, data.c_str(), data.size(), 0);
}