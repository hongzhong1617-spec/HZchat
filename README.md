# HZchat
## 简介
基于c++17的聊天室，是我学习c++所写的第一个项目，是用来学习c++语法、socket编程、mysql连接、多线程编程等知识点的。目前的成果还很粗糙，服务端用的是select单线程多路复用收发消息，mysql存储登录注册信息。客户端一个线程收消息，一个线程发消息，windows端_getch重写输入逻辑，打字与回退，linux端（windows wsl ubuntu）termios实现类似_getch功能，两端都是以重绘输入缓冲区的方式解决输入字符与收到的消息镶嵌问题。服务端和客户端都实现了错误日志方便改bug。总之项目还很粗糙并且稚嫩，以后也许还会继续改进，比如服务端加多线程，实现登陆注册收发消息的并行；再比如linux端用epoll提高并发。

## 支持
  - **操作系统**
    - linux    
    - windows
  - **编译器**
    - g++
    - msvc
    
## 运行
  - **msvc(windows)**  
  1. 克隆仓库  
  2. 使用vs打开slnx文件，server属性设置，c/c++常规，附加包含目录，添加connector/c++ 里的include文件夹路径。  
  3. 创建数据库，用mysql执行  
```sql
drop database if exists HZChat;
create database HZChat;
use HZChat

CREATE TABLE user_auth (
    id            INT AUTO_INCREMENT PRIMARY KEY,
    username      VARCHAR(50)  NOT NULL UNIQUE,
    nickname      VARCHAR(50)  NOT NULL DEFAULT '用户',
    password_hash VARCHAR(255) NOT NULL,
    salt          VARCHAR(32)  NOT NULL,
    created_at    DATETIME     NOT NULL DEFAULT CURRENT_TIMESTAMP
);
``` 
  如果你用的是自己创建的用户，并且没有读这个数据库表权限的话，需要给这个用户加权限  
```sql
grant select,delete,update,insert on user_auth to '你的用户名'@'localhost';
```  
  4. 改配置文件，server文件夹里找到server.ini和mysql.ini,client文件夹里找到client.ini，将里边的对应字段改成自己的，比如client.ini的ip字段改成你的公网ip或者穿透节点ip，mysql.ini改成你的用户。
  5. 配置成release模式，先执行server，再执行client   
  - **注：server使用了mysql server以及mysql connector/c++，如果windows上没有需要自行下载，所建数据库保持数据库名、表名、字段名一致即可**  
  
  - **linux**
  1. 克隆仓库
  ```
  git clone https://github.com/hongzhong1617-spec/HZchat.git
  ```
  2. 构建并运行server
  ```
  cd HZchat/server
  g++ mysqlconn.cpp Server.cpp ServerApp.cpp -o hzchatserver -lmysqlcppconn
  ./hzchatserver
  ```
  3. 构建并运行server  
  ```
  cd ..
  cd client
  g++ Client.cpp ClientApp.cpp -o hzchatclient -pthread
  ./hzchatclient
  ```  
  - **注：如果你想直接用linux下的mysql数据库，则需要下载完整的linux版的mysql并加上connector/c++，然后参考上边windows创建数据库，建表，创建用户，设置权限，或者直接用root用户；而如果你想在linux用windows下的mysql，并且linux环境就在windows wsl上，则推荐镜像网络，参考*笔记.txt*第十三条问题。linux下同样要像windows那样改配置文件**