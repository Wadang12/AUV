#ifndef SENSOR_IMU_H
#define SENSOR_IMU_H

#include "ros/ros.h"
#include "sensor/IMU_msg.h"  // 确保消息类型与您的包和消息文件名匹配
#include "utils.h"           // 确保utils.h在正确的位置
#include <string>
#include <unistd.h>
#include <vector>
#include <sstream>
#include <iomanip>
#include <sys/socket.h>      // 添加这一行

class SensorIMU {
public:
    SensorIMU(const std::string& ip, int port);
    ~SensorIMU();
    void imu_Read();

private:
    void imu_Parse(const std::string& data);
    void imu_Publish(float roll, float pitch, float yaw);

    int sockfd;
    ros::NodeHandle nh;
    ros::Publisher imu_pub;
};

#endif // SENSOR_IMU_H

