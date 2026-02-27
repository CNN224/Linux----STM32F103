#ifndef SQL_CONNECT_H
#define SQL_CONNECT_H

#include <mysql/mysql.h>
#include <string>
#include <vector>
#include <map>
using SqlResult = std::vector<std::map<std::string, std::string>>;

class SqlConnect
{
public:
  SqlConnect(const std::string &host, const std::string &user,
             const std::string &passwd, const std::string &db_name,
             uint16_t port = 3306);
  ~SqlConnect();
  // 连接数据库，失败抛异常
  void connect();

  // 断开连接
  void disconnect();

  // 判断是否已连接
  bool is_connected() const;

  // 执行非查询SQL（INSERT/UPDATE/DELETE）
  int execute_non_query(const std::string &sql);

  // 执行查询SQL（SELECT）
  SqlResult execute_query(const std::string &sql);

private:
  MYSQL *mysql_;
  MYSQL_RES *result_;
  std::string host_;
  std::string user_;
  std::string passwd_;
  std::string db_name_;
  uint16_t port_;
  bool connected_;

  void check_connection();
  void free_result();
};

#endif
