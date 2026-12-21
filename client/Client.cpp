#include "client.h"
#include <iostream>
#include <cstring>
#include <thread>

client::client() {
#ifdef _WIN32
	WSADATA data;
	if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
	{
		int e = GET_LAST_ERROR();
		std::string _err = "WSAStartup ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		exit(1);
	}
#endif
}

client:: ~client() {
	CLOSE_SOCKET(_fd);

#ifdef _WIN32
	WSACleanup();
#endif
}
void client::login_menu()
{
	char c;
	std::this_thread::sleep_for(std::chrono::seconds(2));
	while (1)
	{
		//system("cls");
		{
			std::lock_guard<std::mutex> lock(mtx_cout);
			clear_input();
			std::cout << "========================================================================" << std::endl;
			std::cout << "                                  欢迎使用HZchat						  " << std::endl;
			std::cout << "========================================================================" << std::endl;
			std::cout << "                           1.登录（若没有账号，请注册）                 " << std::endl;
			std::cout << "                           2.注册（若已有账号，请登录）                 " << std::endl;
			std::cout << "                           3.退出程序                                   " << std::endl;
			std::cout << "========================================================================" << std::endl;
			std::cout << "[请输入序号] > " << std::flush;
		}
		std::cin >> c;
		std::cin.ignore();
		switch (c) {
			case '1': 
				if (send_login() == false) {
					clear_input();
					std::cerr << ERR << "登录失败，请重试" << std::endl;
					std::this_thread::sleep_for(std::chrono::seconds(2));
				}
				else chat_menu();
				break;
			case '2':
				if (send_rgst() == false) {
					clear_input();
					std::cerr << ERR << "注册失败，请重试" << std::endl;
					std::this_thread::sleep_for(std::chrono::seconds(2));
				}
				break;
			case '3':
				exit(0);
			default:
				clear_input();
				std::cerr << ERR << "请输入正确序号" << std::endl;
				std::this_thread::sleep_for(std::chrono::seconds(2));
				break;
		}
		//std::cout << "[你] > " << std::flush;
		//std::string a;
		//std::cin >> a;
		//std::cin.ignore();
		//std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
		//std::cout << "[你] > " << a << std::endl;
	}
}
bool client::send_login()
{
	//system("cls");
	std::string account;
	std::string password;
	std::cout << "========================================================================" << std::endl;
	std::cout << "                                欢迎使用HZchat                          " << std::endl;
	std::cout << "========================================================================" << std::endl;
	std::cout << "                                     登录                               " << std::endl;
	std::cout << "========================================================================" << std::endl;
	while(1)
	{
		std::cout << "[请输入16位账号] > " << std::flush;
		std::cin >> account;
		std::cin.ignore();
		if (account.size() == 16) break;
		else 
		{
			std::cerr << ERR << "账号位数不匹配，请重新输入" << std::endl;
			std::this_thread::sleep_for(std::chrono::seconds(2));
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
		}
	}
	while(1)
	{
		std::cout << "[请输入不大于16位、不小于6位密码] > " << std::flush;
		std::cin >> password;
		std::cin.ignore();
		size_t psw_len = password.size();
		if (psw_len < 6 || psw_len > 16)
		{
			std::cerr << ERR << "密码过长或过短，请重新输入" << std::endl;
			std::this_thread::sleep_for(std::chrono::seconds(2));
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
		}
		else break;
	}
	_write(pack_msg(account + password, LOGIN_CHAT));
	{
		std::unique_lock<std::mutex> lock(mtx);
		cv.wait(lock, [this] {return LOGIN_STATUS != 0;});
	}
	if (LOGIN_STATUS == 1) 
	{
		self_name = account;
		return true;
	}
	else if (LOGIN_STATUS == 2) {
		{
			std::lock_guard<std::mutex> lock(mtx);
			LOGIN_STATUS = 0;
		}
		return false;
	}
	else return false;
}

bool client::send_rgst()
{
	//system("cls");
	std::string account;
	std::string password;
	std::cout << "========================================================================" << std::endl;
	std::cout << "                                欢迎使用HZchat                          " << std::endl;
	std::cout << "========================================================================" << std::endl;
	std::cout << "                                    注册                                " << std::endl;
	std::cout << "========================================================================" << std::endl;

	while (1)
	{
		std::cout << "[请设置16位账号] > " << std::flush;
		std::cin >> account;
		std::cin.ignore();
		if (account.size() == 16) break;
		else
		{
			std::cerr << ERR << "账号位数不匹配，请重新输入" << std::endl;
			std::this_thread::sleep_for(std::chrono::seconds(2));
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
			
		}
	}
	while (1)
	{
		std::cout << "[请设置不大于16位、不小于6位密码] > " << std::flush;
		std::cin >> password;
		std::cin.ignore();
		size_t psw_len = password.size();
		if (psw_len < 6 || psw_len > 16)
		{
			std::cerr << ERR << "密码过长或过短，请重新输入" << std::endl;
			std::this_thread::sleep_for(std::chrono::seconds(2));
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
			std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
		}
		else
		{
			std::string pswd;
			std::cout << "[确认密码] > " << std::flush;
			std::cin >> pswd;
			std::cin.ignore();
			if (pswd == password) break;
			else
			{
				std::cerr << ERR << "与原密码不一致，请重新输入" << std::endl;
				std::this_thread::sleep_for(std::chrono::seconds(2));
				std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
				std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
			}		
		}	
	}
	_write(pack_msg(account + password, REGISTER_CHAT));
	{
		std::unique_lock<std::mutex> lock(mtx);
		cv.wait(lock, [this] {return REGISTER_STATUS != 0;});
	}
	if (REGISTER_STATUS == 1) return true;
	else if (REGISTER_STATUS == 2) {
		{
			std::lock_guard<std::mutex> lock(mtx);
			REGISTER_STATUS = 0;
		}
		return false;
	}
	else return false;
}

void client::chat_menu()
{
	{
		std::lock_guard<std::mutex> lock(mtx_cout);
		clear_input();
		std::cout << "========================================================================" << std::endl;
		std::cout << "                              HZchat聊天室                              " << std::endl;
		std::cout << "========================================================================" << std::endl;
		std::cout << "                        [全体聊天格式：/all 内容]                       " << std::endl;
		std::cout << "                        [私聊格式：/to 对方用户名 内容]                 " << std::endl;
		std::cout << "                        [查看在线列表：/online]                         " << std::endl;
		std::cout << "                        [退出登录：/logout]                         " << std::endl;
		std::cout << "========================================================================" << std::endl;
		redraw_input();
	}
	while (1) {
		unsigned char c;
		c = _getch();
		//if (c == 224 || c == 0) {
		//	_getch();
		//	continue;
		//}
		if (c == '\r' || c == '\n') {
			uint8_t re_send = send_msg(current_input);
			if (re_send == 1) {
				std::lock_guard<std::mutex> lock(mtx_input);
				current_input.clear();
			}
			else if(re_send == 2){
				cout_result(ERR + "发送消息失败，请检查输入格式/私聊对象是否在线");
			}
			else if (re_send == 3) {
				std::lock_guard<std::mutex> lock(mtx_input);
				clear_input();
				current_input.clear();
				std::string Info = "退出登录";
				std::cerr << SST << Info << std::endl;
				log(level::Info, Info);
				return;
			}
			redraw_input();
		}
		else if (c == 8 || c == 127) {//退格键
			if (!current_input.empty()) {
				size_t c_len = current_input.size() - 1;
				if ((static_cast<unsigned char>(current_input[c_len]) & 0xC0) == 0x80) 
				{
					while (c_len > 0 && ((static_cast<unsigned char>(current_input[c_len]) & 0xC0) == 0x80))
					{
						c_len--;
					}
					std::lock_guard<std::mutex> lock(mtx_input);
					current_input.erase(c_len);
				}
				else
				{
					std::lock_guard<std::mutex> lock(mtx_input);
					current_input.pop_back();
				}
			}
			redraw_input();
		}
		else if (c >= 32) {
			{
				std::lock_guard<std::mutex> lock(mtx_input);
				current_input += static_cast<char>(c);
			}
			redraw_input();
		}
		//std::cout << "\033[1A\033[2K\r";   // 上移、清行、回行首
	}
}

uint8_t client::send_msg(const std::string& buf)
{
	size_t len = buf.size();
	if (len < 5) return 2;
	if (buf.substr(0, 3) == "/to") {
		redraw_input();
		if (len < 21) return 2;
		auto other = std::find(online_user.begin(), online_user.end(), buf.substr(4, 16));
		if (other != online_user.end()) {
			_write(pack_msg(*other + buf.substr(21, len - 21), PRIVATE_CHAT));
			return 1;
		}
		else return 2;
	}
	else if (buf.substr(0, 4) == "/all") {
		_write(pack_msg(buf.substr(5, len - 5), ALL_CHAT));
		return 1;
	}
	else if (buf.substr(0, 7) == "/online") {
		display_online();
		return 1;
	}
	else if (buf.substr(0, 7) == "/logout") {
		_write(pack_msg("", LOGOUT_CHAT));
		return 3;
	}
	else {
		std::cout << ERR << std::endl;
		return 2;
	}
}

bool client::connect_host(const std::string& host, unsigned short int _port) {
	_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (_fd == INVALID_SOCKET)
	{
		int e = GET_LAST_ERROR();
		std::string _err = "socket ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		return false;
	}

	struct sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(_port);
	inet_pton(AF_INET, host.data(), &addr.sin_addr);

	if (connect(_fd, (struct sockaddr*)&addr, sizeof(addr)) != 0)
	{
		int e = GET_LAST_ERROR();
		std::string _err = "connect ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		return false;
	}

	std::thread recv_th(&client::recv_loop, this);
	recv_th.detach();

	return true;
}

int client::_write(const char* buf, size_t len) {
	int num_send = send(_fd, buf, len, 0);
	int e = GET_LAST_ERROR();
	if (num_send <= 0) {
		std::string _err = "send失败：" + error_name(e);
		cout_result(ERR + _err);
		if (e == ERR_INTR)
		{
			log(level::Warn, _err);
			return 0;
		}
		else 
		{
			log(level::Error, _err);
			exit(1);
		}
	}
	else {
		cout_result("发送成功");
	}
		
	return num_send;
}

void client::_write(const std::string& str)
{
	size_t len = str.size();
	size_t send_rest = len;
	while (send_rest) {
		int res = _write(str.data() + (len - send_rest), send_rest);
		if (res == 0) continue;
		else send_rest -= res;
	}
}

void client::display_online()
{
	std::lock_guard<std::mutex> lock(mtx_cout);
	clear_input();
	for (int i = 0; i < online_user.size(); i++) {
		std::cout << SST << "成员" << online_user[i] << "在线" << std::endl;
	}
	redraw_input();
}

void client::redraw_input()
{
	std::lock_guard<std::mutex> lock(mtx_input);
	clear_input();
	std::cout << "[你]> " << std::flush;
	std::cout << current_input << std::flush;
}

void client::clear_input()
{
	std::cout << "\r\033[K";    // 1. 回到当前行首，清空输入行
	//std::cout << "\033[1A";     // 2. 光标上移到上一行
	//std::cout << "\r\033[2K";   // 3. 回到上一行首，清空整行
}

void client::cout_result(const std::string& res)
{
	std::lock_guard<std::mutex> lock(mtx_cout);
	clear_input();
	std::cout << res << std::endl;
	redraw_input();
}

void client::recv_loop()
{
	{
		std::lock_guard<std::mutex> lock(mtx_cout);
		std::cout << "接收线程，启动！" << std::endl;
	}
	char buf[2048];
	while (1)
	{
		int read_num = recv(_fd, buf, 2048, 0);
		int e = GET_LAST_ERROR();
		if (read_num < 0)
		{
			std::string _err = "read失败：" + error_name(e);
			cout_result(ERR + _err);
			if (e == ERR_INTR)
			{
				log(level::Warn, _err);
				continue;
			}
			else
			{
				log(level::Error, _err);
				exit(1);
			}
		}
		else if (read_num == 0) {
			clear_input();
			std::string _err = "服务器关闭/未启动";
			std::cout << ERR << _err << std::endl;
			log(level::Info, _err);
			exit(1);
		}
		else
		{
			//{
			//	std::lock_guard<std::mutex> lock(mtx_cout);
			//	clear_input();
				//std::cout << "接收到 " << read_num << " 字节，数据如下：" << std::endl;
				//for (int i = 0; i < read_num; ++i) {
				//	printf("%02X ", (unsigned char)buf[i]);
				//}
				//printf("\n");
				//std::cout << "接收到：" << read_num << std::endl;
			//	redraw_input();
			//}
			recv_buffer.append(buf, read_num);
			recv_loop_unpack();
		}
	}
}

void client::recv_loop_unpack()
{
	while (1)
	{
		uint8_t type_msg;
		std::string res;
		int i_recv = unpack_msg(recv_buffer, type_msg, res);
		switch (i_recv) {
		case 0:
			return;
		case 1:
			return;
		case 2:
			switch (type_msg) {
				{
				case LOGIN_CHAT:
					if (res == "登录成功！") {
						{
							std::lock_guard<std::mutex> lock(mtx);
							LOGIN_STATUS = 1;
						}
						cv.notify_all();
						cout_result(SST + self_name + ":" + res);
						log(level::Info, self_name + ":" + res);
					}
					else {
						{
							std::lock_guard<std::mutex> lock(mtx);
							LOGIN_STATUS = 2;
						}
						cv.notify_all();
						cout_result(ERR + self_name + ":" + res);
						log(level::Warn, self_name + ":" + res);
					}
					break;
				case REGISTER_CHAT:
					if (res == "注册成功！") {
						{
							std::lock_guard<std::mutex> lock(mtx);
							REGISTER_STATUS = 1;
						}
						cv.notify_all();
						cout_result(SST + self_name + ":" + res + " 前往登录");
						log(level::Info, self_name + ":" + res);
					}
					else {
						{
							std::lock_guard<std::mutex> lock(mtx);
							REGISTER_STATUS = 2;
						}
						cv.notify_all();
						cout_result(ERR + self_name + ":" + res);
						log(level::Warn, self_name + ":" + res);
					}
					break;
				case SYSTEM_CHAT:
					cout_result(SST + "用户" + res + "已上线");
					{
						std::lock_guard<std::mutex> lock(mtx);
						online_user.push_back(res);
					}
					break;
				case ALL_CHAT:
					cout_result(A + res);
					break;
				case PRIVATE_CHAT:
					cout_result(PRVT + res);
					break;
				case ERROR_CHAT:
					cout_result(ERR + res);
					log(level::Warn, res);
					break;
				case ONLINE_CHAT:
				{
					size_t len = res.size();
					int num = len % 16;
					if (num == 0) {
						std::lock_guard<std::mutex> lock(mtx);
						for (int i = 0; i < len; i += 16) {
							std::string t = res.substr(i, 16);
							online_user.push_back(t);
						}
					}
					else {
						cout_result(ERR + "在线成员非法包！");
						log(level::Warn, "在线成员非法包！");
					}
				}
					break;
				case OFFLINE_CHAT:
					auto it = std::find(online_user.begin(), online_user.end(), res);
					if (it != online_user.end())
					{
						std::lock_guard<std::mutex> lock(mtx);
						online_user.erase(it);
					}
					cout_result(SST + "用户" + res + "已下线");
					break;
				}
			default:
				break;
			}
			break;
		default:
			break;
		}
	}
}

void client::log(level lv, const std::string& buf)
{
	static std::mutex mtx1;
	static std::ofstream file("client.log", std::ios::app);
	std::lock_guard<std::mutex> lock(mtx1);
	auto now_time = std::chrono::system_clock::now();
	std::time_t t = std::chrono::system_clock::to_time_t(now_time);
	char ts[64];
	std::strftime(ts, sizeof(ts), "%Y-%m-%D %H:%M:%S", std::localtime(&t));
	file << "[" << ts << "][" << level_name(lv) << "]" << buf << std::endl;
}
