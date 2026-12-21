#pragma once
#include <memory>
#include <mysql/jdbc.h>
class mysqlconn
{
public:
	mysqlconn();
	~mysqlconn();
	std::string connect_mysql(
		const std::string& user, 
		const std::string& psw, 
		const std::string& database);
	std::vector<std::vector<std::string>> mysql_query(
		const std::string& sql,
		const std::vector<std::string>& param = {});
	int execute(
		const std::string& sql,
		const std::vector<std::string>& param = {});
private:
	sql::Connection* my_conn;
};

