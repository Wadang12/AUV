#ifndef SENSOR_AP_H
#define SENSOR_AP_H

#include "ros/ros.h"
#include "sensor/AP_msg.h"  // 确保消息类型与您的包和消息文件名匹配
#include "utils.h"           // 确保utils.h在正确的位置
#include <string>
#include <unistd.h>
#include <vector>
#include <sstream>
#include <iomanip>

class SensorAP {
public:
    SensorAP(const std::string& ip, int port);
    ~SensorAP();
    void ap_Read();

private:
    void ap_Parse(const std::string& data);
    void ap_Publish(float alt, float depth);

    int sockfd;
    ros::NodeHandle nh;
    ros::Publisher ap_pub;
};

#endif // SENSOR_AP_H

