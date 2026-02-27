#include "sql_connect.h"
#include <stdexcept>
#include <iostream>
#include <cstring>

SqlConnect::SqlConnect(const std::string &host, const std::string &user,
                       const std::string &passwd, const std::string &db_name,
                       uint16_t port) : host_(host), user_(user), passwd_(passwd),
                                        db_name_(db_name), port_(port), mysql_(nullptr),
                                        result_(nullptr), connected_(false)
{
    mysql_ = mysql_init(nullptr);
    if (!mysql_)
    {
        throw std::runtime_error("mysql init failed");
    }
}
SqlConnect::~SqlConnect()
{
    disconnect();
    if (mysql_)
    {
        mysql_close(mysql_);
    }
}
void SqlConnect::disconnect()
{
    if (connected_)
    {
        mysql_free_result(result_);
        mysql_close(mysql_);
        mysql_ = mysql_init(nullptr);
        connected_ = false;
    }
}

void SqlConnect::connect()
{
    if (connected_)
        return;
    if (!mysql_real_connect(mysql_, host_.c_str(), user_.c_str(),
                            passwd_.c_str(), db_name_.c_str(),
                            port_, nullptr, 0))
    {
        throw std::runtime_error("MySQL连接失败: " + std::string(mysql_error(mysql_)));
    }
    if (mysql_set_character_set(mysql_, "utf8") != 0)
    {
        throw std::runtime_error("设置字符集失败: " + std::string(mysql_error(mysql_)));
    }
    connected_ = true;
    std::cout << "数据库连接成功" << std::endl;
}

bool SqlConnect::is_connected() const
{
    return connected_;
}
// 非查询，增删改查
int SqlConnect::execute_non_query(const std::string &sql)
{
    check_connection();

    if (mysql_query(mysql_, sql.c_str()) != 0)
    {
        throw std::runtime_error("执行SQL语句失败: " + std::string(mysql_error(mysql_)));
    }
    return mysql_affected_rows(mysql_);
}

SqlResult SqlConnect::execute_query(const std::string &sql)
{
    check_connection();
    free_result();
    if (mysql_query(mysql_, sql.c_str()) != 0)
    {
        throw std::runtime_error("查询失败: " + std::string(mysql_error(mysql_)) + " SQL: " + sql);
    }
    result_ = mysql_store_result(mysql_);
    if (!result_)
    {
        throw std::runtime_error("获取结果集失败: " + std::string(mysql_error(mysql_)));
    }
    SqlResult result;
    MYSQL_FIELD *fields = mysql_fetch_fields(result_);
    unsigned int num_fields = mysql_num_fields(result_);
    MYSQL_ROW row;

    while ((row = mysql_fetch_row(result_)))
    {
        std::map<std::string, std::string> row_data;
        unsigned long *lengths = mysql_fetch_lengths(result_);
        for (unsigned int i = 0; i < num_fields; ++i)
        {
            std::string value;
            if (row[i])
            {
                value.assign(row[i], lengths[i]);
            }
            row_data[fields[i].name] = value;
        }
        result.push_back(row_data);
    }
    return result;
}
void SqlConnect::check_connection()
{
    if (!connected_)
    {
        throw std::runtime_error("数据库未连接");
    }
}
void SqlConnect::free_result()
{
    if (result_)
    {
        mysql_free_result(result_);
        result_ = nullptr;
    }
}