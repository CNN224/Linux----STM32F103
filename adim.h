#ifndef ADIM_H
#define ADIM_H

#include "sql_connect.h"
#include <string>
#include <vector>

class Admin
{
public:
    Admin(SqlConnect *db);

    // 处理管理员命令并返回结果
    std::string process_command(const std::string &command);

private:
    // 分割命令为参数列表
    std::vector<std::string> split_command(const std::string &cmd);

    // 商品管理
    std::string add_goods(const std::vector<std::string> &args);
    std::string delete_goods(const std::vector<std::string> &args);
    std::string query_all(const std::vector<std::string> &args);
    std::string update_goods(const std::vector<std::string> &args);
    std::string validate_goods_fields(const std::vector<std::string> &args);
    // 会员管理
    std::string add_member(const std::vector<std::string> &args);
    std::string delete_member(const std::vector<std::string> &args);
    std::string query_all_m(const std::vector<std::string> &args);
    std::string update_member(const std::vector<std::string> &args);

    
    // 帮助信息
    std::string get_help();

    SqlConnect *db_; // 数据库连接指针，不负责释放
};

#endif // ADIM_H
