#include "sensor_TP.h"

SensorTP::SensorTP(const std::string& ip, int port) {
    sockfd = utils::Socket(ip, port);
    if (sockfd == -1) {
        ROS_ERROR("Unable to connect to TP, exiting.");
        exit(EXIT_FAILURE);
    }

    tp_pub = nh.advertise<sensor::TP_msg>("tp_data", 1000);
}

SensorTP::~SensorTP() {
    close(sockfd);
}

void SensorTP::tp_Read() {
    char buffer[1024] = {0};
    ros::Rate loop_rate(10);  // 设置循环频率为10Hz

    while (ros::ok()) {
        int n = read(sockfd, buffer, 1024);
        if (n > 10) {
            tp_Parse(std::string(buffer, n));
        }

        ros::spinOnce();
        loop_rate.sleep();  // 等待以保持10Hz频率
    }
}

void SensorTP::tp_Parse(const std::string& data) {
    if (data.find("\x01\x03\x08") != std::string::npos && utils::checkCRC16(data)) {
        // 解析数据
        float pressure = utils::Byte2Float(data.substr(3, 4));
        float temperature = utils::Byte2Float(data.substr(7, 4));

        tp_Publish(temperature, pressure);
    }
}

void SensorTP::tp_Publish(float temperature, float depth) {
    sensor::TP_msg tp_msg;
    tp_msg.temp = temperature;
    tp_msg.depth = depth;

    tp_pub.publish(tp_msg);

    ROS_INFO("Published Temperature: %f, Depth: %f", temperature, depth);
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "sensor_tp_node");
    SensorTP sensorTP("192.168.1.7", 23); // 实际的IP和端口
    sensorTP.tp_Read();
    return 0;
}
