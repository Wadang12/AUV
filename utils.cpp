#include "utils.h"

namespace utils {

    int Socket(const std::string& ip, int port, int max_attempts, int retry_delay) {
        int sockfd;
        struct sockaddr_in servaddr;

        for (int attempt = 0; attempt < max_attempts; ++attempt) {
            sockfd = socket(AF_INET, SOCK_STREAM, 0);
            if (sockfd == -1) {
                ROS_WARN("Failed to create socket. Attempt %d/%d", attempt + 1, max_attempts);
                sleep(retry_delay);
                continue;
            }

            servaddr.sin_family = AF_INET;
            servaddr.sin_port = htons(port);

            if (inet_pton(AF_INET, ip.c_str(), &servaddr.sin_addr) <= 0) {
                ROS_WARN("Invalid address/ Address not supported. Attempt %d/%d", attempt + 1, max_attempts);
                close(sockfd);
                sleep(retry_delay);
                continue;
            }

            if (connect(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) != 0) {
                ROS_WARN("Connection Failed. Attempt %d/%d", attempt + 1, max_attempts);
                close(sockfd);
                sleep(retry_delay);
                continue;
            }

            return sockfd; // 成功连接
        }

        return -1; // 所有尝试失败
    }

	//小端模式
    float Byte2Float(const std::string& bytes) {
        unsigned char swapped[4];
        for(int i = 0; i < 4; i++) {
            swapped[i] = bytes[i];
        }
        float value;
        std::memcpy(&value, swapped, sizeof(float));
        return value;
    }
    
    int Byte2Int(const char bytes[]) {
        unsigned char swapped[4];
        for (int i = 0; i < 4; i++) {
            swapped[i] = bytes[i];
        }
        int value;
        std::memcpy(&value, swapped, sizeof(int));
        return value;
    }
    
    //小端模式
    void floatTobytes(float data, char bytes[])
    {
        // 位操作时 使用一个unsigned int变量来作为位容器。
        int i;
        size_t length = sizeof(float);
        char* pdata = (char*)&data; //把float类型的指针强制转换为unsigned char型
        for (i = 0; i < length; i++)
        {
            bytes[i] = *pdata++;//把相应地址中的数据保存到unsigned char数组中
        }
        return;
    }

    void uint16Tobytes(uint16_t data, char bytes[])
    {
        // 大端模式.0
        int i;
        char* pdata = (char*)&data;
        for (i = 0; i < 2; i++) {
            bytes[1-i] = *pdata++;
        }
        return;
    }

    void uint32Tobytes(uint32_t data, char bytes[])
    {
        // 大端模式
        int i;
        char* pdata = (char*)&data;
        for (i = 0; i < 4; i++) {
            bytes[3-i] = *pdata++;
        }
        return;
    }

 bool checkSum(const std::string& data) {
    if (data.length() < 2) {
        // 数据长度至少为2字节，因为需要去掉第一个字节
        return false;
    }

    unsigned char sum = 0;
    for (size_t i = 1; i < data.length(); ++i) {
        sum += static_cast<unsigned char>(data[i]);
    }
    return sum == 0;  // 检查总和的低位是否为零
}


    bool checkNMEA(const std::string& nmea_sentence) {
        size_t star_pos = nmea_sentence.find('*');
        if (star_pos == std::string::npos || star_pos + 2 >= nmea_sentence.length()) {
            return false; // 没有校验和或格式不正确
        }

        unsigned char calc_checksum = 0;
        for (size_t i = 1; i < star_pos; ++i) {
            calc_checksum ^= nmea_sentence[i];
        }

        unsigned char sent_checksum;
        std::stringstream ss;
        ss << std::hex << nmea_sentence.substr(star_pos + 1, 2);
        ss >> sent_checksum;

        return calc_checksum == sent_checksum;
    }

    bool checkCRC16(const std::string& data) {
        // CRC16校验的实现
        // 这里需要您提供具体的CRC16计算方法或公式
        // 以下是一个示例实现，可能需要根据您的具体情况进行调整
        if (data.length() < 4) {
            return false; // 数据长度不足以包含CRC
        }

        unsigned int crc = 0xFFFF; // 初始值
        for (size_t i = 0; i < data.length() - 2; i++) {
            crc ^= static_cast<unsigned char>(data[i]);
            for (int j = 0; j < 8; j++) {
                if (crc & 0x0001) {
                    crc = (crc >> 1) ^ 0xA001; // 多项式
                } else {
                    crc >>= 1;
                }
            }
        }
        // 检查CRC是否匹配
        unsigned int sent_crc = static_cast<unsigned char>(data[data.length() - 2]) | (static_cast<unsigned char>(data[data.length() - 1]) << 8);
        return crc == sent_crc;
    }

    bool checkCRC16(const char data[], int length) {
        // CRC16校验的实现
        // 这里需要您提供具体的CRC16计算方法或公式
        // 以下是一个示例实现，可能需要根据您的具体情况进行调整
        if (length < 4) {
            return false; // 数据长度不足以包含CRC
        }

        unsigned int crc = 0xFFFF; // 初始值
        for (size_t i = 0; i < length - 2; i++) {
            crc ^= static_cast<unsigned char>(data[i]);
            for (int j = 0; j < 8; j++) {
                if (crc & 0x0001) {
                    crc = (crc >> 1) ^ 0xA001; // 多项式
                }
                else {
                    crc >>= 1;
                }
            }
        }
        // 检查CRC是否匹配
        unsigned int sent_crc = (unsigned int)(unsigned char)(data[length - 2]) + (unsigned int)(unsigned char)(data[length - 1]) * 256;
        return crc == sent_crc;
    }

    void crc16(char data[], int length, char byte[]) {

        if (length < 4) {
            return; // 数据长度不足以包含CRC
        }

        unsigned int crc = 0xFFFF; // 初始值
        for (size_t i = 0; i < length; i++) {
            crc ^= static_cast<unsigned char>(data[i]);
            for (int j = 0; j < 8; j++) {
                if (crc & 0x0001) {
                    crc = (crc >> 1) ^ 0xA001; // 多项式
                }
                else {
                    crc >>= 1;
                }
            }
        }
        char* p = (char*)&crc;
        byte[0] = p[0];
        byte[1] = p[1];
    }


    uint16_t BytesToUint16(char data[]) {
        uint16_t* result;
        char pdata[2] = { 0 };
        pdata[0] = data[1];
        pdata[1] = data[0];
        result = (uint16_t *)&pdata[0];
        return *result;
    }

    uint32_t BytesToUint32(char data[]) {
        uint32_t* result;
        result = (uint32_t*)&data[0];
        return *result;
    }
}
