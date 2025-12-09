#include "sensor_AP.h"

SensorAP::SensorAP(const std::string& ip, int port) {
    sockfd = utils::Socket(ip, port);
    if (sockfd == -1) {
        ROS_ERROR("Unable to connect to AP, exiting.");
        exit(EXIT_FAILURE);
    }

    ap_pub = nh.advertise<sensor::AP_msg>("ap_data", 1000);
}

SensorAP::~SensorAP() {
    close(sockfd);
}

void SensorAP::ap_Read() {
    char buffer[1024] = {0};
    ros::Rate loop_rate(4);  // 设置循环频率为4Hz

    while (ros::ok()) {
        int n = read(sockfd, buffer, 1024);
        if (n > 0) {
            ap_Parse(std::string(buffer, n));
        }

        ros::spinOnce();
        loop_rate.sleep();  // 等待以保持4Hz频率
    }
}

void SensorAP::ap_Parse(const std::string& data) {
    if (utils::checkNMEA(data)) {
        std::istringstream ss(data);
        std::string token;
        std::getline(ss, token, ',');
        if (token == "SPRVAT") {
            std::string altitude_str, depth_str;
            std::getline(ss, altitude_str, ','); // 获取高度值
            std::getline(ss, depth_str, ','); // 跳过单位M
            std::getline(ss, depth_str, ','); // 获取压力值

            float altitude = std::stof(altitude_str);
            float depth = std::stof(depth_str); // 假设深度值直接从压力值转换

            ap_Publish(altitude, depth);
        }
    }
}

void SensorAP::ap_Publish(float altitude, float depth) {
    sensor::AP_msg ap_msg;
    ap_msg.alt = altitude;
    ap_msg.depth = depth;

    ap_pub.publish(ap_msg);

    ROS_INFO("Published Altitude: %f, Depth: %f", altitude, depth);
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "sensor_ap_node");
    SensorAP sensorAP("192.168.1.7", 23); // 实际的IP和端口
    sensorAP.ap_Read();
    return 0;
}
