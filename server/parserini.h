#pragma once
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <iostream>
using inidata = std::map<std::string, std::map<std::string, std::string>>;
inline std::string trim(const std::string& s) {
	size_t start = s.find_first_not_of(" \n\t\r");
	size_t end = s.find_last_not_of(" \n\t\r");
	return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}
inline inidata parserini(const std::string& filename)
{
	inidata data;
	std::ifstream file(filename);
	std::string line;
	std::string currentsection;
	while (std::getline(file, line)) {
		line = trim(line);
		if (line.empty())continue;
		if (line[0] == ';' || line[0] == '#') continue;
		if (line.front() == '[' && line.back() == ']') {
			currentsection = trim(line.substr(1, line.size() - 2));
		}
		else {
			size_t pos = line.find('=');
			if (pos != std::string::npos) {
				std::string key = trim(line.substr(0, pos));
				std::string value = trim(line.substr(pos + 1));
				data[currentsection][key] = value;
			}
		}
	}
	return data;
}