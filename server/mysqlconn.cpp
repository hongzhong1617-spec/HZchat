#include "mysqlconn.h"

mysqlconn::mysqlconn()
{
    my_conn = nullptr;
}

mysqlconn::~mysqlconn()
{
    if (my_conn)
    {
        my_conn->close();
        delete my_conn;
    }
}

std::string mysqlconn::connect_mysql(
    const std::string& user,
    const std::string& psw,
    const std::string& database)
{
    try {
        sql::Driver* driver = sql::mysql::get_driver_instance();
        my_conn = driver->connect("tcp://127.0.0.1:3306", user, psw);
        my_conn->setSchema(database);
        return "";
    }
    catch (sql::SQLException& e) {
        std::string _err = e.what() + std::to_string(e.getErrorCode());
        return _err;
    }
}

std::vector<std::vector<std::string>> mysqlconn::mysql_query(const std::string& sql, const std::vector<std::string>& param)
{
    std::vector<std::vector<std::string>> query_result;
    if (my_conn == nullptr) return query_result;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(my_conn->prepareStatement(sql));
        for (int i = 0; i < param.size(); i++)
        {
            pstmt->setString(i + 1, param[i]);
        }
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        size_t colume_count = res->getMetaData()->getColumnCount();
        while (res->next()) {
            std::vector<std::string> row;
            for (size_t i = 1; i <= colume_count; i++) {
                if (res->isNull(i)) {
                    row.push_back("");
                }
                else {
                    row.push_back(res->getString(i));
                }
            }
            query_result.push_back(row);
        }
    }
    catch (sql::SQLException& e) {
        std::cerr << "查询出错：" << e.what() << std::endl;
    }
    return query_result;
}

int mysqlconn::execute(const std::string& sql, const std::vector<std::string>& param)
{
    if (my_conn == nullptr) {
        return -1;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(my_conn->prepareStatement(sql));
        for (size_t i = 0; i < param.size(); i++) {
            pstmt->setString(i + 1, param[i]);
        }
        int affected_rows = pstmt->executeUpdate();
        return affected_rows;
    }
    catch (sql::SQLException& e) {
        std::cerr << "执行失败" << std::endl;
        return -1;
    }
    return 0;
}
