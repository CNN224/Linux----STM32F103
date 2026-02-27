#include "adim.h"
#include <sstream>
#include <stdexcept>
#include <iostream>
Admin::Admin(SqlConnect *db) : db_(db)
{
    if (!db)
    {
        throw std::invalid_argument("数据库指针不能为空");
    }
}

std::string Admin::process_command(const std::string &command)
{
    std::vector<std::string> args = split_command(command);
    if (args.empty())
    {
        return "命令为空";
    }

    if (args[0] == "admin_command:add_goods")
    {
        return add_goods(args);
        std::cout << args[0] << std::endl;
    }
    else if (args[0] == "admin_command:delete_goods")
    {
        return delete_goods(args);
    }
    else if (args[0] == "admin_command:query_goods")
    {
        return query_all(args);
    }
    else if(args[0] == "admin_command:update_goods")
    {
        return update_goods(args);
    }
     else if (args[0] == "admin_command:add_member")
    {
        return add_member(args);
    }
    else if (args[0] == "admin_command:delete_member")
    {
        return delete_member(args);
    }
    else if (args[0] == "admin_command:update_member")
    {
        return update_member(args);
    }
      else if (args[0] == "admin_command:query_member")
    {
        return query_all_m(args);
    }
    else if (args[0] == "help")
    {
        return get_help();
    }
    else
    {
        return "未知命令: " + args[0] + "，输入help查看帮助";
    }
}

std::vector<std::string> Admin::split_command(const std::string &cmd)
{
    std::vector<std::string> result;
    std::stringstream ss(cmd);
    std::string part;

    while (ss >> part)
    {
        result.push_back(part);
    }
    return result;
}

std::string Admin::add_goods(const std::vector<std::string> &args)
{
   
    if (args.size() != 6)
    {
        return "参数错误，正确格式: add_goods 编号 名称 价格 品牌";
    }

    try
    {
      // 字段列表补充为5个（与值数量匹配），并修正拼接和类型问题
// 1. 补充拼接的+号；2. 修正最后一个值的引号；3. 若price是数值类型则去掉单引号

    std::string sql = "INSERT INTO goods (id, name, price, brand, stock) "
                  "VALUES ('" + args[1] + "', '" + args[2] + "', '" +
                  args[3] + "', '" + args[4] + "', '" + args[5] + "')";  // 补充+号，修正最后一个引号  // 补充+号，修正拼接
        int rows = db_->execute_non_query(sql);
        return "成功添加 " + std::to_string(rows) + " 个商品";
    }
    catch (const std::exception &e)
    {
        return "添加失败: " + std::string(e.what());
    }
}

std::string Admin::delete_goods(const std::vector<std::string> &args)
{
    
    if (args.size() != 2)
    {
        return "参数错误，正确格式: del_goods 编号";
    }

    try
    {
        std::string sql = "DELETE FROM goods WHERE id = '" + args[1] + "'";
        int rows = db_->execute_non_query(sql);
        return rows > 0 ? "成功删除 " + std::to_string(rows) + " 个商品" : "未找到商品";
    }
    catch (const std::exception &e)
    {
        return "删除失败: " + std::string(e.what());
    }
}
std::string Admin::query_all(const std::vector<std::string> &args)
{
  

    std::string res = "goods_list:\n编号\t名称\t价格\t品牌\t数量\n";
    try
    {
        
        if (args.size() > 1&&args[1]!= "all")
        {
            std::string sql = "SELECT * FROM goods WHERE id = '" + args[1] + "'";
        

        auto result = db_->execute_query(sql);
        if (result.empty())
        {
            return "未找到商品";
        }

        for (const auto &row : result)
        {
            res += row.at("id") + "\t" + row.at("name") + "\t" +
                   row.at("price") + "\t" + row.at("brand") + "\t"+row.at("stock") +"\n";
        }
        }
        else if(args.size() > 1&&args[1]=="all")
        {
           std::string sql = "SELECT id, name, price, brand, stock FROM goods";
           auto result = db_->execute_query(sql);
        if (result.empty())
        {
            return "暂时无商品，请添加";
        } 

        for (const auto &row : result)
        {
         
            res += row.at("id") + "\t" + row.at("name") + "\t" +
                   row.at("price") + "\t" + row.at("brand") + "\t"+row.at("stock") + "\n";
        }
        }
        return res;
    }
    catch (const std::exception &e)
    {
        
         return "查询失败: " + std::string(e.what());
    }
}
std::string Admin::update_goods(const std::vector<std::string> &args)
{
  

    if (args.size() !=6 )
    { 
        return "参数错误，正确格式: update_goods_price 商品ID 新价格";
    }

    try
    {
        // 构建更新价格的SQL语句：根据商品ID定位，更新price字段
       std::string sql = "UPDATE goods SET "
                          "id = '" + args[1] + "', "          // 新ID
                          "name = '" + args[2] + "', "        // 新名称
                          "price = '" + args[3] + "', "         // 新价格（数值型不加引号）
                          "brand = '" + args[4] + "', "       // 新品牌
                          "stock = '" + args[5] + "' "          // 新库存（数值型不加引号）
                          "WHERE id = '" + args[1] + "'";     // 按原ID定位商品
        // 执行SQL（非查询操作，返回受影响的行数）
        int rows = db_->execute_non_query(sql);
        
        if (rows == 0)
        {
            return "修改失败：未找到ID为 " + args[1] + " 的商品";
        }
        
        return "成功修改 " + std::to_string(rows) + " 个商品的价格";
    }
    catch (const std::exception &e)
    {
        return "修改价格失败: " + std::string(e.what());
    }
}
std::string Admin::add_member(const std::vector<std::string> &args)
{
   
    if (args.size() != 5)
    {
        return "参数错误，正确格式:admin_command:query_member";
    }
    try
    {
        std::string sql = "INSERT INTO members (id, name, phone, balance) "
                  "VALUES ('" + args[1] + "', '" + args[2] + "', '" + args[3] + "', '"+ args[4] +"')";
        int rows = db_->execute_non_query(sql);

         std::string update_sql = "UPDATE members "
                                 "SET time = reg_date "  // 直接将time设为reg_date的值
                                 "WHERE id = '" + args[1] + "'";  // 定位当前会员
        db_->execute_non_query(update_sql);

        return "成功添加 " + std::to_string(rows) + " 个会员";
    }
    catch (const std::exception &e)
    {
        return "添加失败: " + std::string(e.what());
    }
}

std::string Admin::delete_member(const std::vector<std::string> &args)
{
   if (args.size() != 2)
    {
        return "参数错误，正确格式: del_goods 编号";
    }

    try
    {
        std::string sql = "DELETE FROM members WHERE id = '" + args[1] + "'";
        int rows = db_->execute_non_query(sql);
        return rows > 0 ? "成功删除 " + std::to_string(rows) + " 个会员" : "未找到会员";
    }
    catch (const std::exception &e)
    {
        return "删除失败: " + std::string(e.what());
    }
}
std::string Admin::query_all_m(const std::vector<std::string> &args)
{

    std::string res = "member_list:\n会员ID\t名称\t余额\t电话\t时间\n";
    try
    {
        
        if (args.size() > 1&&args[1]!="all")
        {
                    std::string sql = "SELECT * FROM members WHERE "
                          "id = '" + args[1] + "' OR "  // ID精确匹配
                          "name = '" + args[1] + "' OR "  // 姓名模糊匹配（支持部分匹配）
                          "phone = '" + args[1] + "'";  // 手机号精确匹配
        

        auto result = db_->execute_query(sql);
        if (result.empty())
        {
            return "未找到会员";
        }

        for (const auto &row : result)
        {
            res += row.at("id") + "\t" + row.at("name") + "\t" +
                   row.at("phone") + "\t" + row.at("balance")+"\t" +row.at("time") + "\n";
        }
        }
        else if(args.size() > 1&&args[1]=="all")
        {
           std::string sql = "SELECT id, name,phone, balance,time FROM members";
           auto result = db_->execute_query(sql);
        if (result.empty())
        {
            return "暂时无会员，请添加";
        }

        for (const auto &row : result)
        { 
          res += row.at("id") + "\t" + row.at("name") + "\t" +
                   row.at("phone") + "\t" + row.at("balance")+"\t" +row.at("time") + "\n";
        }
        }
        return res;
    }
    catch (const std::exception &e)
    {
        return "查询失败: " + std::string(e.what());
    }
}

std::string Admin::update_member(const std::vector<std::string> &args)
{
 
    if (args.size() > 5)
    {
        return "参数错误，正确格式:admin_command:update_member";
    }

    try
    {
        // 构建更新价格的SQL语句：根据商品ID定位，更新price字段
       std::string sql = "UPDATE members SET "
                          "id = '" + args[1] + "', "         
                          "name = '" + args[2] + "', "       
                          "balance = " + args[3] + ", "       
                          "phone = " + args[4] + " "         
                          "WHERE id = '" + args[1] + "'";     
        // 执行SQL（非查询操作，返回受影响的行数）
        int rows = db_->execute_non_query(sql);
        
        if (rows == 0)
        {
            return "修改失败：未找到ID为 " + args[1] + " 的会员";
        }
        
        return "成功修改 " + std::to_string(rows) + " 个会员";
    }
    catch (const std::exception &e)
    {
        return "修改价格失败: " + std::string(e.what());
    }
}
std::string Admin::get_help()
 {
    return "管理员命令:\n"
           "add_goods 编号 名称 价格 品牌 - 添加商品\n"
           "del_goods 编号 - 删除商品\n"
           "add_member 会员号 姓名 - 添加会员\n"
           "recharge 会员号 金额 - 会员充值\n"
           "query_goods [关键词] - 查询商品\n"
           "help - 显示帮助\n"
           "exit - 退出";
}

