#ifndef SENSOR_EC_H
#define SENSOR_EC_H

#include "ros/ros.h"
#include "sensor/EC_msg.h"  // 确保消息类型与您的包和消息文件名匹配
#include "utils.h"          // 确保utils.h在正确的位置
#include <string>
#include <unistd.h>
#include <vector>
#include <sstream>
#include <iomanip>

class SensorEC {
public:
    SensorEC(const std::string& ip, int port);
    ~SensorEC();
    void ec_Read();

private:
    void ec_Parse(const std::string& data);
    void ec_Publish(float yaw, float pitch, float roll);

    int sockfd;
    ros::NodeHandle nh;
    ros::Publisher ec_pub;
};

#endif // SENSOR_EC_H

