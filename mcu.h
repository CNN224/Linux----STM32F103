#ifndef MCU_H
#define MCU_H

#include "sql_connect.h"
#include "cus_thread.h"  
#include <string>
#include <ctime>
#include <functional>
class CustomerThread; 
class McuDevice
{
public:
    // 传感器数据结构
    using SendMsgCallback = std::function<void(const std::string&)>;

    struct SensorData
    {
        std::string temperature;
        std::string humidity;
        std::string id;
        time_t timestamp;
    };

     McuDevice(SqlConnect* db,CustomerThread * customer_thread_);

    // 处理单片机发送的数据
    std::string process_data(const std::string &data);
   

private:
    // 解析传感器数据
    SensorData parse_data(const std::string &data);

    // 保存传感器数据到数据库
    void save_sensor_data(const SensorData &data);

    // 处理RFID数据
    std::string process_rfid(const std::string &id);
    std::string process_rfid_m(const std::string &id);


    SqlConnect *db_; 
    SendMsgCallback send_callback_;        // 数据库连接指针，不负责释放
    std::string temp_;            // 当前温度
    std::string humidity_;        // 当前湿度
    std::string last_rfid_; // 最后识别的RFID
    CustomerThread* customer_thread_;
};

#endif // MCU_H
