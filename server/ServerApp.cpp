#include"server.h"
#include<iostream>
int main() {
	#ifdef _WIN32
		SetConsoleCP(CP_UTF8);
		SetConsoleOutputCP(CP_UTF8);
	#else
		signal(SIGPIPE, SIG_IGN);    
	#endif
	inidata res = parserini("server.ini");
	std::string ip = res["server"]["ip"];
	int port = std::stoi(res["server"]["port"]);
	server a(ip, port);
	a.run();
}