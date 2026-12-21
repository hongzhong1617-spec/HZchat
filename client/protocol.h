#pragma once
#include<cstdint>
#include<cstring>

inline std::string pack_msg(const std::string& sd_buf, uint8_t type_msg) {
	size_t len = sd_buf.size();
	std::string result;//(len + 4, "A");
	result.resize(len + 5);
	memcpy(&result[0], &len, 4);
	memcpy(&result[4], &type_msg, 1);
	memcpy(&result[5], &sd_buf[0], len);
	return result;
}
inline int unpack_msg(std::string& rc_buf, uint8_t& type_msg, std::string& result) {
	size_t num = rc_buf.size();
	int len = 0;
	if (num < 5) return 1;//半包
	memcpy(&len, &rc_buf[0], 4);
	if (len > 1024 * 1024)
	{
		result = "Invalid packet length.";
		rc_buf.clear();
		return 0;//非法包
	}
	if (num < 5 + len) return 1;//半包
	if (len > 0) result = rc_buf.substr(5, len);
	else result = "";
	type_msg = rc_buf[4];
	rc_buf.erase(0, 5 + len);
	return 2;
}
