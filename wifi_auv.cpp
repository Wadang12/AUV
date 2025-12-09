#include <iostream>
#include <ros/ros.h>
#include <stdio.h>
#include <string>
#include <ctime> 
#include <utils.h> 
#include<voice.h>
#include <thread>
#include <future>
#include <numeric>
#include <chrono>
#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <net/if.h>
#include <ifaddrs.h> 
using namespace std;

int main(int argc, char** argv) {
    // 创建UDP套接字
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return -1;
    }
    // 获取指定网络接口的索引
    /*struct ifaddrs* ifaddr, * ifa;
    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        close(sockfd);
        return -1;
    }
    int interfaceIndex = 0;
    for (ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == nullptr) continue;
        if (ifa->ifa_addr->sa_family == AF_INET) { // IPv4
            if (strcmp(ifa->ifa_name, "eth0") == 0) { // 替换为你的网口名称
                interfaceIndex = if_nametoindex(ifa->ifa_name);
                break;
            }
        }
    }
    freeifaddrs(ifaddr);
    if (interfaceIndex == 0) {
        std::cerr << "Interface not found" << std::endl;
        close(sockfd);
        return -1;
    }
    // 设置套接字选项以绑定到指定网络接口
    if (setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_IF, &interfaceIndex, sizeof(interfaceIndex)) < 0) {
        perror("setsockopt");
        close(sockfd);
        return -1;
    }
    */
    // 设置客户端地址和端口
    struct sockaddr_in clientAddr;
    memset(&clientAddr, 0, sizeof(clientAddr));
    clientAddr.sin_family = AF_INET;
    clientAddr.sin_port = htons(9600); // 客户端端口号
    clientAddr.sin_addr.s_addr = INADDR_ANY; // 自动选择IP地址

    // 绑定套接字到指定端口
    if (bind(sockfd, (struct sockaddr*)&clientAddr, sizeof(clientAddr)) < 0) {
        std::cerr << "Bind failed" << std::endl;
        close(sockfd);
        return -1;
    }
    // 设置服务器地址和端口
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(16000); // 服务器端口号
    inet_pton(AF_INET, "192.168.5.230", &serverAddr.sin_addr); // 服务器IP地址
    // 接收服务器的响应
    char buffer[1024];
    struct sockaddr_in fromAddr;
    socklen_t fromAddrLen = sizeof(fromAddr);
   
        int recvLen = recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr*)&fromAddr, &fromAddrLen);
        if (recvLen > 0) {
            std::cout << "Received response from server: " << buffer << std::endl;
            cout<<fromAddr.sin_port<<fromAddr.sin_addr.s_addr;
            // 要发送的消息
            const char* message = "abcdefghijk";
            int sendLen = sendto(sockfd, message, strlen(message), 0, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
            if (sendLen < 0) {
                std::cerr << "Failed to send message" << std::endl;
                close(sockfd);
                return -1;
            }
            std::cout << "Message sent to server: " << message << std::endl;
            close(sockfd);
            return 1;
        }
        else {
            std::cerr << "Failed to receive response" << std::endl;
        }
    
    return 0;
}
