#pragma once
#include <string>
#include <unordered_map>
#include <condition_variable>
#include "common.h"

class client {
public:
	client();
	~client();
	void login_menu();
	bool send_login();
	bool send_rgst();
	void chat_menu();
	uint8_t send_msg(const std::string& buf);
	bool connect_host(const std::string& host, unsigned short int _port);
	int _write(const char* buf, size_t len);
	void _write(const std::string& str);
	void display_online();
	void redraw_input();
	void clear_input();
	void cout_result(const std::string& res);
	void recv_loop();
	void recv_loop_unpack();
	void log(level lv, const std::string& buf);
private:
	std::string _address;
	std::mutex mtx;
	std::mutex mtx_cout;
	std::mutex mtx_input;
	std::condition_variable cv;
	uint8_t REGISTER_STATUS = 0;
	uint8_t LOGIN_STATUS = 0;
	unsigned short int _port;
	socket_t _fd;
	std::string self_name;
	std::string recv_buffer;
	std::string current_input;
	std::vector<std::string> online_user;
};