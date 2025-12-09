#ifndef SENSOR_TP_H
#define SENSOR_TP_H

#include "ros/ros.h"
#include "sensor/TP_msg.h"  // 确保消息类型与您的包和消息文件名匹配
#include "utils.h"           // 确保utils.h在正确的位置
#include <string>
#include <unistd.h>
#include <vector>
#include <sstream>
#include <iomanip>

class SensorTP {
public:
    SensorTP(const std::string& ip, int port);
    ~SensorTP();
    void tp_Read();

private:
    void tp_Parse(const std::string& data);
    void tp_Publish(float temperature, float depth);

    int sockfd;
    ros::NodeHandle nh;
    ros::Publisher tp_pub;
};

#endif // SENSOR_TP_H

