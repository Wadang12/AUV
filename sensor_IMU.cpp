#include "sensor_IMU.h"

SensorIMU::SensorIMU(const std::string& ip, int port) {
    sockfd = utils::Socket(ip, port);
    if (sockfd == -1) {
        ROS_ERROR("Unable to connect to IMU, exiting.");
        exit(EXIT_FAILURE);
    }

    // 发送初始化信息给IMU
    const char* init_msg = "\xFA\xFF\x10\x00\xF1";
    send(sockfd, init_msg, 5, 0);
    //send(sockfd, init_msg, strlen(init_msg), 0);

    usleep(100000); // 延时0.1秒

    imu_pub = nh.advertise<sensor::IMU_msg>("imu_data", 1000);
}

SensorIMU::~SensorIMU() {
    close(sockfd);
}

void SensorIMU::imu_Read() {
    char buffer[1024] = {0};
    ros::Rate loop_rate(30);  // 设置循环频率要大于发布频率

    while (ros::ok()) {
        int n = read(sockfd, buffer, 1024);
        if (n > 0) {
            imu_Parse(std::string(buffer, n));
        }
        ros::spinOnce();
        loop_rate.sleep();  // 控制循环频率
    }
}

void SensorIMU::imu_Parse(const std::string& data) {
    size_t start = data.find("\xFA\xFF\x36");
 
    if (start != std::string::npos && utils::checkSum(data)) {
        float roll = utils::Byte2Float(data.substr(start + 7, 4));
        float pitch = utils::Byte2Float(data.substr(start + 11, 4));
        float yaw = utils::Byte2Float(data.substr(start + 15, 4));
        imu_Publish(roll, pitch, yaw);
    }
}

void SensorIMU::imu_Publish(float roll, float pitch, float yaw) {
    sensor::IMU_msg imu_msg;
    imu_msg.roll = roll;
    imu_msg.pitch = pitch;
    imu_msg.yaw = yaw;

    imu_pub.publish(imu_msg);

    ROS_INFO("Published IMU Data - Roll: %f, Pitch: %f, Yaw: %f", roll, pitch, yaw);
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "sensor_imu_node");
    SensorIMU sensorIMU("192.168.1.7", 23); // 实际的IP和端口
    sensorIMU.imu_Read();
    return 0;
}
