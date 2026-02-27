#include "cus.h"
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <chrono>   // 用于 std::chrono 时间功能
#include <thread>   // 用于 std::this_thread 线程休眠功能
#include <iomanip>  // 用于格式化控制
#include <sstream>  // 用于字符串流
std::string Customer::global_id; 
int Customer::global_id_flag = 0; 
Customer::Customer(SqlConnect *db) : db_(db), balance_(0)
{
    if (!db)
    {
        throw std::invalid_argument("数据库指针不能为空");
    }

// ... 其他函数实现
}


std::string Customer::process_command(const std::string &command)
{

try{
    std::vector<std::string> args = split_command(command);
    std::cout << "解析后的 args 共 " << args.size() << " 个元素：" << std::endl;
for (size_t i = 0; i < args.size(); ++i) {  // si ze_t 对应 vector 索引类型
    std::cout << args[i] << std::endl;
}
    if (args.empty() || args[0].substr(0, 9) != "checkout:") {
            
            return "结算命令格式错误";
           
        }
        return add_to_cart(args);
   }
   catch (const std::exception &e)
   {
        return "操作失败: " + std::string(e.what());
   }
   
}

std::vector<std::string> Customer::split_command(const std::string &cmd) 
{
 std::vector<std::string> result;
    std::stringstream ss(cmd);
    std::string line;

    // 按行分割（处理多行命令）
    while (std::getline(ss, line)) {
        if (!line.empty()) {  // 跳过空行
            result.push_back(line);
        }
    }
    return result;
}

std::string Customer::add_to_cart(const std::vector<std::string> &args)
{
 
    
   try {
        global_id_flag = 1; 
       
        // 步骤1：解析首行，获取总价（格式："checkout:\t100.00"）
        size_t tab_pos = args[0].find("\t");
        if (tab_pos == std::string::npos) {
            return "总价格式错误";
            
        }
        std::string total_str = args[0].substr(tab_pos + 1);
        double total = std::stod(total_str);  // 客户端计算的总价
        
        // 步骤2：解析商品明细（从第1行开始，格式："1003\t3"）
        std::vector<std::pair<std::string, int>> goods_list;  // 存储(商品ID, 购买数量)
        for (size_t i = 1; i < args.size(); ++i) {  // 从第1行开始遍历商品
            std::string line = args[i];
            size_t goods_tab_pos = line.find("\t");
            if (goods_tab_pos == std::string::npos) {
                return "商品格式错误: " + line;
            }
            std::string goods_id = line.substr(0, goods_tab_pos);
            std::string num_str = line.substr(goods_tab_pos + 1);
            int buy_num = std::stoi(num_str);  // 购买数量

            goods_list.emplace_back(goods_id, buy_num);
        }

        // 步骤3：等待刷卡获取会员ID（现有逻辑）
        std::string id_checkout;
        auto start_time = std::chrono::steady_clock::now();
        const int timeout_ms = 3000;
        bool got_id = false;

        while (true) {
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start_time
            ).count();

            if (elapsed_ms >= timeout_ms) break;
            if (!Customer::global_id.empty()) {
                id_checkout = Customer::global_id;
                Customer::global_id.clear();
                got_id = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        Customer::global_id_flag = 0;
        if (!got_id) {
            return "超时未检测到刷卡，请重试";
        }

        // 步骤4：扣减会员余额（现有逻辑）
        std::string sql = "SELECT balance FROM members WHERE id = '" + id_checkout + "'";
        auto result_checkout = db_->execute_query(sql);
        if (result_checkout.empty()) {
            return "未找到会员";
        }
        double balance = std::stod(result_checkout[0].at("balance"));
        if (balance < total) {
            return "余额不足，当前余额: " + std::to_string(balance) + "，需支付: " + std::to_string(total);
        }
        double new_balance = balance - total;
        std::stringstream ss;
         ss <<std::setprecision(1) << new_balance;
// 说明：
// - std::noshowpoint：默认不显示小数点（除非有小数部分）
// - std::setprecision(1)：最多保留1位有效小数

            std::string new_balance_str = ss.str();

        sql = "UPDATE members SET balance = " + std::to_string(new_balance) + 
              " WHERE id = '" + id_checkout + "'";
        db_->execute_non_query(sql);
    
        // 步骤5：扣减商品库存（新增逻辑）
        for (size_t i = 0; i < goods_list.size(); ++i) {
    const std::string& goods_id = goods_list[i].first;  // 获取商品ID（pair的第一个元素）
    int buy_num = goods_list[i].second;                 // 获取购买数量（pair的第二个元素）
    
    // 以下是原有逻辑（不变）
    // 查询当前库存
    sql = "SELECT stock FROM goods WHERE id = '" + goods_id + "'";
    auto goods_result = db_->execute_query(sql);
    if (goods_result.empty()) {
        return "未找到商品: " + goods_id;
    }
    int current_stock = std::stoi(goods_result[0].at("stock"));

    // 检查库存是否充足
    if (current_stock < buy_num) {
        return "商品 " + goods_id + " 库存不足，当前库存: " + std::to_string(current_stock);
    }

    // 扣减库存并更新
    int new_stock = current_stock - buy_num;
    sql = "UPDATE goods SET stock = " + std::to_string(new_stock) + 
          " WHERE id = '" + goods_id + "'";
    db_->execute_non_query(sql);
    }

        return "结算成功！消费";
    } catch (const std::exception &e) {
        return "操作失败: " + std::string(e.what());
    } catch (...) {
        return "操作失败: 发生未知错误";
    } 
}

std::string Customer::get_help()
{
    return "客户命令:\n"
           "login 会员号 - 登录会员\n"
           "add_cart 商品编号 数量 - 添加商品到购物车\n"
           "del_cart 商品编号 - 从购物车移除商品\n"
           "clear_cart - 清空购物车\n"
           "checkout - 结算\n"
           "query_cart - 查看购物车\n"
           "query_balance - 查看余额\n"
           "help - 显示帮助\n"
           "exit - 退出";
}
 

















 