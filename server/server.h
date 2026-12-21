#pragma once
#include <string> 
#include <unordered_map>
#include "common.h"
#include "mysqlconn.h"
#include "picosha2.h"

class server {
public:
	server(const std::string address, unsigned short int port);
	~server();
	void handle_recv(socket_t fd);
	void handle_invalid_pck(std::string &buf, socket_t fd);
	void handle_login(std::string& buf, socket_t fd);
	void handle_register(std::string& buf, socket_t fd);
	void handle_allchat(std::string& buf, socket_t fd);
	void handle_privatechat(const std::string& buf, socket_t fd);
	void handle_logoutinchat(const std::string& buf, uint8_t type_msg);
	void handle_logout(socket_t fd);
	void handle_send_pck(const std::string& buf, socket_t fd, uint8_t type_msg);
	void send_online_user(socket_t fd);
	void display(std::vector<std::vector<std::string>> res);
	int run();
	void disconn(socket_t fd);
	void log(level lv, const std::string& buf);
private:
	std::string _address;
	unsigned short int _port;
	socket_t _fd;
	bool _running;
	std::unique_ptr<mysqlconn> myconn;
	struct clientsession {
		std::string user_name = "游客";
		bool is_login = false;
	};
	std::unordered_map<socket_t, clientsession> _clients;
	std::unordered_map<socket_t, std::string> recv_buffer;
	static constexpr const char* SQL_CHECK_USER = "SELECT id FROM user_auth WHERE username = ?";
	static constexpr const char* SQL_REGISTER_USER = "INSERT INTO user_auth(username, nickname, password_hash, salt) value(?, ?, ?, ?)";
	static constexpr const char* SQL_LOGIN_USER = "SELECT nickname, password_hash, salt from user_auth WHERE username = ?";
};
