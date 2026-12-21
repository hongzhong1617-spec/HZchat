#pragma once
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN 
#define FD_SETSIZE 1024
#include<WinSock2.h>
#include<ws2tcpip.h>
#include<conio.h>
#pragma comment(lib, "ws2_32.lib")

#define CLOSE_SOCKET(s) closesocket(s)
#define GET_LAST_ERROR() WSAGetLastError()
typedef SOCKET socket_t;
const int ERR_INTR = WSAEINTR;
const int ERR_WOULDBLOCK = WSAEWOULDBLOCK;
const int ERR_CONNRESET = WSAECONNRESET;
const int ERR_TIMEDOUT = WSAETIMEDOUT;
const int ERR_NOBUFS = WSAENOBUFS;
#else 
#include<sys/socket.h>
#include<arpa/inet.h>
#include<unistd.h>
#include<errno.h>
#include<termios.h>
#include<signal.h>
#include<netinet/in.h>
#include<sys/select.h>

#define CLOSE_SOCKET(s) close(s)
#define GET_LAST_ERROR() errno
#define INVALID_SOCKET (-1)   
#define SOCKET_ERROR   (-1)
typedef int socket_t;
const int ERR_INTR = EINTR;
const int ERR_WOULDBLOCK = EAGAIN;
const int ERR_CONNRESET = ECONNRESET;
const int ERR_TIMEDOUT = ETIMEDOUT;
const int ERR_NOBUFS = ENOBUFS;

inline int _getch(){
	termios o, n;
	tcgetattr(STDIN_FILENO, &o);
	n = o;
	n.c_lflag &= ~(ICANON | ECHO);
	n.c_cc[VMIN] = 1;
	n.c_cc[VTIME] = 0;
	tcsetattr(STDIN_FILENO, TCSANOW, &n);
	unsigned char c;
	read(STDIN_FILENO, &c, 1);
	tcsetattr(STDIN_FILENO, TCSANOW, &o);
	return c;
}

#endif

