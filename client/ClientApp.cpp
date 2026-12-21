#include "client.h"
#include <iostream>

int main()
{
	#ifdef _WIN32
		SetConsoleCP(CP_UTF8);
		SetConsoleOutputCP(CP_UTF8);
	#else
		signal(SIGPIPE, SIG_IGN); 
	#endif
	client a;
	inidata res = parserini("client.ini");
	std::string ip = res["client"]["ip"];
	int port = std::stoi(res["client"]["port"]);
	if (!a.connect_host(ip, port))
	{
		std::string _err = "connect server error";
		std::cerr << ERR << _err << std::endl;
		a.log(level::Error, _err);
		return -1;
	}
	else {
		std::string Info = "连接成功";
		std::cout << SST << Info << std::endl;
		a.log(level::Info, Info);
	}
	a.login_menu();
	return 0;
}