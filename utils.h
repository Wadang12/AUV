#ifndef UTILS_H
#define UTILS_H

#include <ros/ros.h>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sstream>
#include <string>
#include <cstring>
#include <sstream>
#include <vector>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <iterator>
#include <cctype>
#include <iostream>
#include <stdio.h>
#include <ctime> 

namespace utils {
    int Socket(const std::string& ip, int port, int max_attempts = 5, int retry_delay = 1);
    float Byte2Float(const std::string& bytes);
    bool checkSum(const std::string& data);
    bool checkNMEA(const std::string& nmea_sentence);
    bool checkCRC16(const std::string& data);
    bool checkCRC16(const char data[], int length);
    void floatTobytes(float data, char bytes[]);    
    void uint16Tobytes(uint16_t data, char bytes[]);
    void uint32Tobytes(uint32_t data, char bytes[]);
    void crc16(char data[], int length, char byte[]);
    uint16_t BytesToUint16(char data[]);
    int Byte2Int(const char bytes[]);
    uint32_t BytesToUint32(char data[]);
}

#endif // UTILS_H

