#include "myserve.h"
#include <stdexcept>
#include <iostream>
#include <cstring>
#include <chrono>
#include <algorithm>
#include <thread>
#include "main.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include<sys/socket.h> 
#include <arpa/inet.h> 
#endif
Server::Server(uint16_t port, SqlConnect *db) : port_(port), db_(db), listen_fd_(-1)
{
    if (!db)
    {
        throw std::invalid_argument("数据库指针不能为空");
    }
}

Server::~Server()
{
    stop();
}

void Server::start()
{
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ == -1)
    {
        throw std::runtime_error("创建套接字失败: " + std::string(strerror(errno)));
    }

    int opt = 1;

    if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&opt), sizeof(opt)) == -1)
    {
#ifdef _WIN32
        closesocket(listen_fd_);
#else
        close(listen_fd_);
#endif
        throw std::runtime_error("设置套接字选项失败: " + std::string(strerror(errno)));
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY); // 监听所有网络接口
    server_addr.sin_port = htons(port_);

    if (bind(listen_fd_, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
#ifdef _WIN32
        closesocket(listen_fd_);
#else
        close(listen_fd_);
#endif
        throw std::runtime_error("绑定套接字失败: " + std::string(strerror(errno)));
    }

    if (listen(listen_fd_, 10) == -1)
    {
#ifdef _WIN32
        closesocket(listen_fd_);
#else
        close(listen_fd_);
#endif
        throw std::runtime_error("监听失败: " + std::string(strerror(errno)));
    }

#ifdef _WIN32
    unsigned long mode = 1;
    ioctlsocket(listen_fd_, FIONBIO, &mode);
#else
    fcntl(listen_fd_, F_SETFL, O_NONBLOCK);
#endif

    std::cout << "服务器启动成功，监听端口 " << port_ << std::endl;

    while (g_server_running)
    {
        handle_new_connections();
        // 短暂休眠，减少CPU占用
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void Server::stop()
{
    if (listen_fd_ != -1)
    {

#ifdef _WIN32
        closesocket(listen_fd_);
#else
        close(listen_fd_);
#endif

        listen_fd_ = -1;
    }
}

void Server::handle_new_connections()
{
    sockaddr_in client_addr{};
    socklen_t client_addr_len = sizeof(client_addr);

    int client_fd = accept(listen_fd_, (struct sockaddr *)&client_addr, &client_addr_len);
    if (client_fd == -1)
    {
        // 没有新连接，正常情况
        return;
    }

    std::string client_ip = inet_ntoa(client_addr.sin_addr);
    uint16_t client_port = ntohs(client_addr.sin_port);

    std::cout << "新连接: " << client_ip << ":" << client_port << std::endl;
    char type_buf[10] = {0};
    ssize_t len = recv(client_fd, type_buf, sizeof(type_buf) - 1, 0);
    if (len <= 0)
    {
        std::cerr << "无法读取客户端类型" << std::endl;
#ifdef _WIN32
        closesocket(listen_fd_);
#else
        close(listen_fd_);
#endif
        return;
    }
    std::string test;
    test = type_buf;
    //std::string client_type(type_buf, len);
    size_t newline_pos = test.find('\n');
    std::string result;
    if (newline_pos != std::string::npos) {  // 如果找到换行符
        result = test.substr(0, newline_pos);
    } else {  // 如果没有换行符，返回原字符串
        result = test;
    }

    std::cout << "客户端类型: " << result << std::endl;
    // 下面这一行解释一下
    std::lock_guard<std::mutex> lock(mutex_);
    if (result == "admin")
    {
        auto thread = std::make_unique<AdminThread>(client_fd, client_ip, client_port, db_);
        thread->start();
        admin_threads_.push_back(std::move(thread));
    }
    else if (result == "customer")
    {
        auto thread = std::make_unique<CustomerThread>(client_fd, client_ip, client_port, db_);
        thread->start();
        customer_threads_.push_back(std::move(thread));
    }
    else if (result == "mcu")
    {
        AdminThread* admin_thread_ptr = nullptr;
        if (!admin_threads_.empty())
        {
            // 通过 unique_ptr 的 get() 方法获取原始指针
            admin_thread_ptr = admin_threads_.front().get();
        }
        
        CustomerThread* cus_thread_ptr = nullptr;
        if (!customer_threads_.empty())
        {
            // 通过 unique_ptr 的 get() 方法获取原始指针
            cus_thread_ptr = customer_threads_.front().get();
        }
        auto thread = std::make_unique<McuThread>(client_fd, client_ip, client_port, db_,admin_thread_ptr,cus_thread_ptr);
        thread->start();
        mcu_threads_.push_back(std::move(thread));
    }
    else
    {
        std::cerr << "未知客户端类型: " << result << std::endl;
        send(client_fd, "未知客户端类型", 12, 0);
#ifdef _WIN32
        closesocket(listen_fd_);
#else
        close(listen_fd_);
#endif
    }
    cleanup_finished_threads();
}

void Server::cleanup_finished_threads()
{
    // 清理管理员线程
    admin_threads_.erase(std::remove_if(admin_threads_.begin(), admin_threads_.end(),
                                        [](const std::unique_ptr<AdminThread> &t)
                                        {
                                            return !t->is_running();
                                        }),
                         admin_threads_.end());

    // 清理客户线程
    customer_threads_.erase(std::remove_if(customer_threads_.begin(), customer_threads_.end(),
                                           [](const std::unique_ptr<CustomerThread> &t)
                                           {
                                               return !t->is_running();
                                           }),
                            customer_threads_.end());

    // 清理单片机线程
    mcu_threads_.erase(std::remove_if(mcu_threads_.begin(), mcu_threads_.end(),
                                      [](const std::unique_ptr<McuThread> &t)
                                      {
                                          return !t->is_running();
                                      }),
                       mcu_threads_.end());
}