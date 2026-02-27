#include "mcu.h"
#include "cus.h"
#include <stdexcept>
#include <ctime>
#include <sstream>
#include <iostream>
#include <map> 
std::map<std::string, int> goods_count_; 
McuDevice::McuDevice(SqlConnect *db,CustomerThread * customer_thread) : db_(db), temp_(""),  // 用空字符串初始化，而非 0
      humidity_(""), customer_thread_(customer_thread) // 空字符串初始化, customer_thread_(customer_thread) 
{
    if (!db)
    {
        throw std::invalid_argument("数据库指针不能为空");
    }

} 

std::string McuDevice::process_data(const std::string &data)
{
    // 数据格式: "TEMP:25.5;HUM:60;ID:123456
    SensorData sensor_data = parse_data(data);

    std::string msg = std::string("温度:") + "\t" + sensor_data.temperature + "\t" +
                      std::string("湿度:")+ "\t" + sensor_data.humidity;

    std::cout<<msg<<" "<< std::endl;     

    if (customer_thread_ != nullptr) {
    customer_thread_->send_message(msg);  // 安全调用
    }
     else{
    std::cerr << "customer_thread_ 为 空，无法发送温度湿度消息" << std::endl;
    }
              
    
    // 如果有RFID数据，处理商品识别
   if (!sensor_data.id.empty() && sensor_data.id.length() == 3)
   {
    return process_rfid(sensor_data.id);
   }

   else if (!sensor_data.id.empty() && sensor_data.id.length() == 2)
   {
    return process_rfid_m(sensor_data.id);
   } 


    // if (send_callback_) 
    // {  // 确保回调有效
    //     send_callback_(msg);
    // }
    return "";
}

// std::string McuDevice::get_current_status()
// {
//     return "当前状态: 温度=" + std::to_string(temp_) + "°C, 湿度=" +
//            std::to_string(humidity_) + "%, 最后ID=" + last_rfid_;
// }

McuDevice::SensorData McuDevice::parse_data(const std::string &data)
{
    SensorData result;
    result.timestamp = time(nullptr);

    std::vector<std::string> parts;
    size_t pos = 0;
    while (pos < data.size())
    {
        size_t end = data.find(';', pos);
        if (end == std::string::npos)
            end = data.size();
        parts.push_back(data.substr(pos, end - pos));
        pos = end + 1;
    }

    for (const auto &part : parts)
    {
        size_t colon = part.find(':');
        if (colon == std::string::npos)
            continue;

        std::string key = part.substr(0, colon);
        std::string value = part.substr(colon + 1);

        if (key == "TEMP")
        {
            result.temperature = value;
            temp_ = result.temperature;
        }
        else if (key == "HUM")
        {
            result.humidity = value;
            humidity_ = result.humidity;
        }
        else if (key == "ID")
        {
            result.id = value;
            last_rfid_ = value;
        }
      
    }

    return result;
}

// void McuDevice::save_sensor_data(const SensorData &data)
// {
//     try
//     {
//         std::string sql = "INSERT INTO sensor_data (temperature, humidity, rfid, gps, timestamp) "
//                           "VALUES (" +
//                           std::to_string(data.temperature) + ", " +
//                           std::to_string(data.humidity) + ", '" + data.id + "', '" +
//                           data.gps + "', FROM_UNIXTIME(" + std::to_string(data.timestamp) + "))";
//         db_->execute_non_query(sql);
//     }
//     catch (...)
//     {
//         // 记录错误但不影响主流程
//         std::cerr << "保存传感器数据失败" << std::endl;
//     }
// }

//divide member or goods 
std::string McuDevice::process_rfid(const std::string &id)
{
    try
    {
        // 查询ID对应的商品
        auto result = db_->execute_query("SELECT * FROM goods WHERE id = '" + id + "'");
        
        if (result.empty())
        {
            // 正确写法：先将第一个字符串字面量转为 std::string
          return "未找到ID对应的商品\t"+id;
        }
        //second
        std::string res = "goods_list:\n编号\t名称\t价格\t品牌\t数量\n";
        
        goods_count_[id]++; 
        // std::string sql = "SELECT * FROM goods WHERE id = '" + id + "'";
        

        // auto results = db_->execute_query(sql);
        // if (result.empty())
        // {
        //     return "未找到商品";
        // }

        for (const auto &row : result)
        {
            int current_count = goods_count_[id]; 
            res += row.at("id") + "\t" + row.at("name") + "\t" +
                   row.at("price") + "\t" + row.at("brand") + "\t"+std::to_string(current_count) +"\n";
        }
        // if (send_callback_) 
        // {  // 确保回调有效
        // send_callback_(res);
        // }
        customer_thread_->send_message(res);
        return " ";
    }
    catch (const std::exception &e)
    {
        return "ID处理失败: " + std::string(e.what());
    }
}

std::string McuDevice::process_rfid_m(const std::string &id)
{
    try
    {
        // 查询ID对应的商品
        auto result = db_->execute_query("SELECT * FROM members WHERE id = '" + id + "'");
        
        if (result.empty())
        {
            // 正确写法：先将第一个字符串字面量转为 std::string
          return "未找到ID对应的会员\t"+id;
        }
        //second
        std::string res = "member_list:\n编号\t名称\t电话\t余额\n";
        std::string res_checkout;
        
        
        // std::string sql = "SELECT * FROM members WHERE id = '" + id + "'";
        

        // auto results = db_->execute_query(sql);
        // if (result.empty())
        // {
        //     return "未找到会员";
        // }

        for (const auto &row : result)
        {
             res += row.at("id") + "\t" + row.at("name") + "\t" +
                   row.at("phone") + "\t" + row.at("balance")+"\t" +row.at("time") + "\n";
            
        }
        if(Customer::global_id_flag)
        {
          for (const auto &res_check : result)
        {
             res_checkout += res_check.at("id") + "\t" + res_check.at("name") + "\t" +
                   res_check.at("phone") + "\t" + res_check.at("balance")+"\t" +res_check.at("time") + "\n";
            Customer::global_id=res_check.at("id");
        }
        }
        
        return res;
    }
    catch (const std::exception &e)
    {
        return "ID处理失败: " + std::string(e.what());
    }
}
