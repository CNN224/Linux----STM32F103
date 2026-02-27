#ifndef CUS_H
#define CUS_H

#include "sql_connect.h"
#include <string>
#include <vector>
#include <map>

class Customer
{
public:
    // 购物车商品结构
    struct CartItem
    {
        std::string id;
        std::string num_str;
        
    };

    Customer(SqlConnect *db);

    // 处理客户命令并返回结果
    std::string process_command(const std::string &command);
    
    std::vector<CartItem>  parseCheckoutData(const std::string& data); // 购物车

    int multiplyStrings(const std::string& a, const std::string& b);

    static std::string global_id;
    static int global_id_flag;
private:
    // 分割命令为参数列表
    std::vector<std::string> split_command(const std::string &cmd);

    // 购物车操作
    std::string add_to_cart(const std::vector<std::string> &args);
    std::string remove_from_cart(const std::vector<std::string> &args);
    std::string clear_cart();

    // 帮助信息
    std::string get_help();

    SqlConnect *db_;             // 数据库连接指针，不负责释放
    std::string member_id_;      // 会员ID
    std::string member_name_;    // 会员姓名
    double balance_;             // 会员余额
 
};

#endif // CUS_H
