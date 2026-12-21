#include "server.h"
#include <iostream>
#include <random>
#include <sstream>
#include <iomanip>

// 生成随机盐的函数
std::string gen_salt() {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> dis(0, 255);

	std::stringstream ss;
	for (int i = 0; i < 16; ++i) {
		ss << std::hex << std::setw(2) << std::setfill('0') << dis(gen);
	}
	return ss.str(); // 返回32个字符的十六进制字符串
}

server::server(const std::string address, unsigned short int port)
	: _address(address)
	, _port(port)
	, _running(false)
{
	myconn = std::make_unique<mysqlconn>();
	inidata res = parserini("mysql.ini");
	std::string user = res["mysql"]["user"];
	std::string password = res["mysql"]["password"];
	std::string _err = myconn->connect_mysql(user, password, "HZchat");
	if (!_err.empty()) {
		std::cerr << ERR << _err << std::endl;
		server::log(level::Error, _err);
		return;
	}

#ifdef _WIN32
	WSADATA data;
	if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
	{
		int e = GET_LAST_ERROR();
		std::string _err = "WSAStartup ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		return;
	}
#endif

	_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (_fd == INVALID_SOCKET)
	{
		int e = GET_LAST_ERROR();
		std::string _err = "socket ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		return;
	}

	struct sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	inet_pton(AF_INET, address.data(), &addr.sin_addr);
	if (bind(_fd, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR)
	{
		int e = GET_LAST_ERROR();
		std::string _err = "bind ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		return;
	}

	if (listen(_fd, 1024) == SOCKET_ERROR) {
		int e = GET_LAST_ERROR();
		std::string _err = "listen ERROR:";
		std::cerr << ERR << _err << e << std::endl;
		log(level::Error, _err + std::to_string(e));
		return;
	}

	_running = true;
	std::cout << "server listening on port:" << _port << std::endl;
}
server:: ~server() {
	CLOSE_SOCKET(_fd);

#ifdef _WIN32
	WSACleanup();
#endif
	std::string _err = "服务器已销毁";
	std::cerr << ERR << _err << std::endl;
	log(level::Warn, _err);
}

void server::handle_recv(socket_t fd)
{
	std::string buf;
	while (1)
	{
		uint8_t type_msg;
		int i_recv = unpack_msg(recv_buffer[fd], type_msg, buf);
		switch (i_recv)
		{
			case 0:
			{
				std::string Info;
				handle_invalid_pck(buf, fd);
				if (_clients[fd].is_login == true)
				{
					_clients[fd].is_login = false;
					handle_logoutinchat(_clients[fd].user_name, OFFLINE_CHAT);
				}
				_clients.erase(fd);
				recv_buffer.erase(fd);
				CLOSE_SOCKET(fd);
				Info = "非法包，断开[fd=" + std::to_string(fd) + "]的连接";
				std::cerr << SST << Info << std::endl;
				log(level::Info, Info);
				return;
			}

			case 1: 
				return;

			case 2:
				switch (type_msg)
				{
					case LOGIN_CHAT:
						handle_login(buf, fd);
						break;
					case REGISTER_CHAT:
						handle_register(buf, fd);
						break;
					case ALL_CHAT:
						handle_allchat(buf, fd);
						break;
					case PRIVATE_CHAT:
						handle_privatechat(buf, fd);
						break;
					case LOGOUT_CHAT:
						handle_logout(fd);
				}
				break;
			default:
				break;
		}
	}
}
void server::handle_invalid_pck(std::string& buf, socket_t fd)
{
	handle_send_pck(buf, fd, ERROR_CHAT);
}
void server::handle_login(std::string& buf, socket_t fd)
{
	std::string Info;
	uint8_t len = buf.size();
	std::string account = buf.substr(0, 16);
	std::string password = buf.substr(16, len - 16);
	auto res = myconn->mysql_query(SQL_LOGIN_USER, { account });
	if (res.empty()) {
		Info = "[" + account + "]账号不存在！";
		std::cout << ERR << Info << std::endl;
		log(level::Warn, Info);
		handle_send_pck(Info, fd, LOGIN_CHAT);
	}
	else {
		std::string hash;
		picosha2::hash256_hex_string(password + res[0][2], hash);
		if (hash == res[0][1]) {
			send_online_user(fd);
			_clients[fd] = { res[0][0], true };
			Info = "[" + account + "]登录成功！";
			log(level::Info, Info);
			handle_send_pck("登录成功！", fd, LOGIN_CHAT);
			std::string Info;
			Info = "[fd=" + std::to_string(fd) + "]的用户:[" + res[0][0] + "]已上线";
			std::cout << SST << Info << std::endl;
			log(level::Info, Info);
			handle_logoutinchat(res[0][0], SYSTEM_CHAT);
		}
		else {
			Info = "[" + account + "]登录失败，密码错误！";
			log(level::Warn, Info);
			handle_send_pck(Info, fd, LOGIN_CHAT);
		}
	}
}
void server::handle_register(std::string& buf, socket_t fd)
{
	std::string Info;
	uint8_t len = buf.size();
	std::string account = buf.substr(0, 16);
	std::string password = buf.substr(16, len - 16);
	auto res = myconn->mysql_query(SQL_CHECK_USER, { account });
	if (res.empty()) {
		std::string salt = gen_salt();
		std::string hash;
		picosha2::hash256_hex_string(password + salt, hash);
		int len = myconn->execute(SQL_REGISTER_USER, {account, account, hash, salt});
		if (len <= 0)
		{
			Info = "[" + account + "]注册失败，账号密码插入mysql失败！";
			log(level::Warn, Info);
			handle_send_pck("注册失败！", fd, REGISTER_CHAT);
		}
		else if (len == 1)
		{
			Info = "[" + account + "]注册成功！";
			log(level::Info, Info);
			handle_send_pck("注册成功！", fd, REGISTER_CHAT);
		}
	}
	else {
		Info = "[" + account + "]注册失败，用户名已存在！";
		log(level::Info, Info);
		handle_send_pck(Info, fd, REGISTER_CHAT);
	}
}
void server::handle_allchat(std::string& buf, socket_t fd)
{
	std::string fd_username = _clients[fd].user_name;
	for (auto p : _clients) {
		if (p.second.is_login == true) handle_send_pck("[" + fd_username + "]:" + buf, p.first, ALL_CHAT);
	}
}
void server::handle_privatechat(const std::string& buf, socket_t fd)
{
	size_t len = buf.size();
	int count = 0;
	std::string fd_username = _clients[fd].user_name;
	std::string msg_username = buf.substr(0, 16);
	std::string msg_content = buf.substr(16, len - 16);
	socket_t to_user;
	for (auto p : _clients) {
		if (p.second.user_name == msg_username) 
		{
			count++;
			if (p.first != fd)
			{
				to_user = p.first;
				if (p.second.is_login == true) handle_send_pck("[" + fd_username + "]对[你]说:" + msg_content, to_user, PRIVATE_CHAT);
				if (_clients[fd].is_login == true) handle_send_pck("[你]对[" + msg_username + "]说:" + msg_content, fd, PRIVATE_CHAT);
			}
			else if (p.first == fd)
			{
				if (_clients[fd].is_login == true)handle_send_pck("[你]对[自己]说:" + msg_content, fd, PRIVATE_CHAT);
			}
			continue;
		}
	}
	if (count == 0) handle_send_pck("未找到用户" + msg_username, fd, ERROR_CHAT);
}
void server::handle_logoutinchat(const std::string& buf, uint8_t type_msg)
{
	for (auto p : _clients) {
		if (p.second.is_login == true)
		{
			handle_send_pck(buf, p.first, type_msg);
		}
	}
}
void server::handle_logout(socket_t fd)
{
	_clients[fd].is_login = false;
	std::string Info;
	Info = "[fd=" + std::to_string(fd) + "]的用户:[" + _clients[fd].user_name + "]已下线";
	std::cout << SST << Info << std::endl;
	log(level::Info, Info);
	handle_logoutinchat(_clients[fd].user_name, OFFLINE_CHAT);
}
void server::handle_send_pck(const std::string& buf, socket_t fd, uint8_t type_msg)
{
	std::string buf1 = pack_msg(buf, type_msg);
	int len = buf1.size();
	while (len)
	{
		int send_len = send(fd, buf1.data() + (buf1.size() - len), len, 0);
		int e = GET_LAST_ERROR();
		if (send_len <= 0)
		{
			std::string _err = "send失败：" + error_name(e);
			std::cout << ERR << _err << std::endl;
			if (e == ERR_INTR)
			{
				log(level::Warn, _err);
				continue;
			}
			else 
			{
				log(level::Error, _err);
				return;
			}
		}
		len -= send_len;
	}
	//std::cout << SST << "向[fd=" << fd << "]发送成功" << std::endl;
}
void server::send_online_user(socket_t fd)
{
	std::string sum_user;
	for (auto p : _clients) {
		if (p.second.is_login == false) continue;
		std::string t = p.second.user_name;
		t.resize(16, '\0');
		sum_user += t;
	}
	handle_send_pck(sum_user, fd, ONLINE_CHAT);
}
void server::display(std::vector<std::vector<std::string>> res)
{
	for (int i = 0; i < res.size(); i++)
	{
		for (int j = 0; j < res[0].size(); j++)
		{
			std::cout << res[i][j] << " ";
		}
		std::cout << std::endl;
	}
}
int server::run() {
	char buf[2048];
	while (_running) {
		fd_set fds;
		FD_ZERO(&fds);
		FD_SET(_fd, &fds);
		socket_t fd_max = _fd;
		for (auto& p : _clients)
		{
			socket_t sock = p.first;
			FD_SET(sock, &fds);
			if (sock > fd_max) fd_max = sock;
		}
		struct timeval vl = { 5, 0 };
		int num_fd = select(fd_max + 1, &fds, NULL, NULL, &vl);
		if (num_fd < 0)
		{
			int e = GET_LAST_ERROR();
			if (e == ERR_INTR) continue;
			std::string _err = "select ERROR:";
			std::cerr << ERR << _err << e << std::endl;
			log(level::Error, _err + std::to_string(e));
			continue;
		}
		if (num_fd == 0) continue;
		if (FD_ISSET(_fd, &fds)) {
			socket_t sock = accept(_fd, NULL, NULL);
			if (sock == INVALID_SOCKET)
			{
				int e = GET_LAST_ERROR();
				std::string _err = "accept ERROR:";
				std::cerr << ERR << _err << e << std::endl;
				log(level::Error, _err + std::to_string(e));
			}
			else {
				clientsession cs;
				_clients.emplace(sock, cs); 
			}
		}
		std::vector<socket_t> fds_fd;
		for (auto p : _clients)
		{
			if(FD_ISSET(p.first, &fds)) fds_fd.push_back(p.first);
		}
		for (size_t i = 0; i < fds_fd.size(); i++) {
			auto fd = fds_fd[i];
			int num_read = recv(fd, buf, 512, 0);
			int e = GET_LAST_ERROR();
			if (num_read < 0)
			{
				std::string _err = "read失败：" + error_name(e);
				std::cout << ERR << _err << std::endl;
				if (e == ERR_INTR)
				{
					log(level::Warn, _err);
					continue;
				}
				else 
				{
					log(level::Error, _err);
					disconn(fd);
					continue;
				}
			}
			else if (num_read == 0) {
				log(level::Warn, "[fd=" + std::to_string(fd) + "]关闭");
				disconn(fd);
				continue;
			}
			else {
				recv_buffer[fd].append(buf, num_read);
				handle_recv(fd);
			}
		}
	}
	return 0;
}

void server::disconn(socket_t fd)
{
	if (_clients[fd].is_login == true)
	{
		_clients[fd].is_login = false;
		handle_logoutinchat(_clients[fd].user_name, OFFLINE_CHAT);
	}
	_clients.erase(fd);
	recv_buffer.erase(fd);
	CLOSE_SOCKET(fd);
	std::string Info = "断开[fd=" + std::to_string(fd) + "]的连接";
	std::cerr << SST << Info << std::endl;
	log(level::Info, Info);
}

void server::log(level lv, const std::string& buf)
{
	static std::mutex mtx;
	static std::ofstream file("server.log", std::ios::app);
	std::lock_guard<std::mutex> lock(mtx);
	auto now_time = std::chrono::system_clock::now();
	std::time_t t = std::chrono::system_clock::to_time_t(now_time);
	char ts[64];
	std::strftime(ts, sizeof(ts), "%Y-%m-%D %H:%M:%S", std::localtime(&t));
	file << "[" << ts << "][" << level_name(lv) << "]" << buf << std::endl;
}
