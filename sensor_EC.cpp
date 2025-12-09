#include "sensor_EC.h"

SensorEC::SensorEC(const std::string& ip, int port) {
    sockfd = utils::Socket(ip, port);
    if (sockfd == -1) {
        ROS_ERROR("Unable to connect to EC, exiting.");
        exit(EXIT_FAILURE);
    }

    ec_pub = nh.advertise<sensor::EC_msg>("ec_data", 1000);
}

SensorEC::~SensorEC() {
    close(sockfd);
}

void SensorEC::ec_Read() {
    char buffer[1024] = {0};
    const char* readCmd = "\x00\x05\x04\xBF\x71";
    
    ros::Rate loop_rate(20);  // 设置循环频率为20Hz
    while (ros::ok()) {
        send(sockfd, readCmd, 5, 0); // 发送读取命令

        int n = read(sockfd, buffer, 1024);
        if (n >10) {  // 确保接收到的数据长度为21字节
            ec_Parse(std::string(buffer, n));
        }
        ros::spinOnce();
        loop_rate.sleep();
    }
}

void SensorEC::ec_Parse(const std::string& data) {
    if (data[4] == '\x05' && data[9] == '\x18' && data[14] == '\x19') {
        float yaw = utils::Byte2Float(data.substr(5, 4));
        float pitch = utils::Byte2Float(data.substr(10, 4));
        float roll = utils::Byte2Float(data.substr(15, 4));
        ec_Publish(yaw, pitch, roll);
    }
}

void SensorEC::ec_Publish(float yaw, float pitch, float roll) {
    sensor::EC_msg ec_msg;
    ec_msg.yaw = yaw;
    ec_msg.pitch = pitch;
    ec_msg.roll = roll;

    ec_pub.publish(ec_msg);

    ROS_INFO("Published EC Data - Pitch: %f, Roll: %f, Yaw: %f", pitch, roll, yaw);
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "sensor_ec_node");
    SensorEC sensorEC("192.168.1.7", 23); // 实际的IP和端口
    sensorEC.ec_Read();
    return 0;
}
