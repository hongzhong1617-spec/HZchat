#pragma once
#include<string>
#include"platform.h"

//颜色封装
const std::string BLUE = "\033[34m";
const std::string PURPLE = "\033[35m";
const std::string GREEN = "\033[32m";
const std::string RED = "\033[31m";
const std::string RESET = "\033[0m";

// 标签封装
const std::string SST = BLUE + "[系统]" + RESET;
const std::string PRVT = PURPLE + "[私聊]" + RESET;
const std::string A = GREEN + "[全体]" + RESET;
const std::string ERR = RED + "[错误]" + RESET;

const uint8_t LOGIN_CHAT = 1;
const uint8_t REGISTER_CHAT = 2;
const uint8_t SYSTEM_CHAT = 3;
const uint8_t ALL_CHAT = 4;
const uint8_t PRIVATE_CHAT = 5;
const uint8_t ERROR_CHAT = 6;
const uint8_t ONLINE_CHAT = 7;
const uint8_t OFFLINE_CHAT = 8;
const uint8_t LOGOUT_CHAT = 9;

const uint8_t ACCOUNT_LENGHTH = 16;

enum class level { Debug, Info, Warn, Error };

inline std::string level_name(level lv) {
	switch (lv) {
	case level::Debug: return "Debug";
	case level::Info: return "Info";
	case level::Warn: return "Warn";
	case level::Error: return "Error";
	default: return "Unknown";
	}
}

inline std::string error_name(int e) {
	switch (e) {
	case ERR_INTR: return "EINTR(被信号打断) 尝试重试(" + std::to_string(e) + ")";
	case ERR_WOULDBLOCK: return "EAGAIN(暂无数据)(" + std::to_string(e) + ")";
	case ERR_CONNRESET: return "ECONNRESET:send(win(连接被重置/对方已关闭) linux(连接被重置)) recv(对端或中间设备发送RST)(" + std::to_string(e) + ")";
#ifdef _WIN32
#else
	case EPIPE: return "EPIPE(对方关闭)(" + std::to_string(e) + ")";
#endif
	default: return "Unknown(" + std::to_string(e) + ")";
	}
}
