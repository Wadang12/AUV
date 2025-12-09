#ifndef CAMERA_PROC_H
#define CAMERA_PROC_H

// 引入所需的头文件和库
#include <ros/ros.h>
#include <image_transport/image_transport.h>
#include <cv_bridge/cv_bridge.h>
#include <sensor_msgs/image_encodings.h>
#include <my_cv/TCM_Data_Msg.h>
#include <math.h>
#include <vector>
#include <Eigen/Geometry>
#include <opencv2/opencv.hpp>
#include <opencv2/core/eigen.hpp>
#include "sensor/IMU_msg.h" 
#include "sensor/EC_msg.h" 

// 定义常量：圆周率、角度转弧度的系数和弧度转角度的系数
constexpr double PI = 3.1415926;
constexpr double RAD_TO_DEG = 180 / PI;
constexpr double DEG_TO_RAD = PI / 180;

// 定义一个将3D点投影到2D的函数
cv::Point2f project(const Eigen::Matrix3f& K, const Eigen::Matrix3f& R, const Eigen::Vector3f& pt3d, float height);

// 定义一个函数，判断一个点是否在图像内
bool isPointInsideImage(const cv::Point2f& pt2d, int img_width, int img_height);

// 图像处理节点类
class ImgProcNode {
public:
    ImgProcNode(ros::NodeHandle nh);
    void imageCb(const sensor_msgs::ImageConstPtr& msg) ;
    // void tcmCb(const my_cv::TCM_Data_Msg::ConstPtr& tcm_data);
    void imuCb(const sensor::IMU_msg::ConstPtr& imu_data);
    void ecCb(const sensor::EC_msg::ConstPtr& ec_data);
    void segment(cv::Mat& img, const Eigen::Matrix3f& R, cv::Mat& cut);
    void preProcess(cv::Mat& img,cv::Mat& gray,cv::Mat& binary);
    void localBinary(cv::Mat& gray, cv::Mat& binary, cv::Mat& localbi);
    void label(cv::Mat& img) ;

private:
    void loadParameters(const ros::NodeHandle& nh);
    image_transport::ImageTransport it_;
    image_transport::Subscriber img_sub_;
    image_transport::Publisher img_cut_pub_;
    image_transport::Publisher img_gray_pub_;
    image_transport::Publisher img_binary_pub_;
    image_transport::Publisher img_localbi_pub_;
    ros::Subscriber tcm_sub_;
    ros::Subscriber imu_sub_;
    ros::Subscriber ec_sub_;
    float roll_ = 1.0, pitch_ = 0.0, yaw_ = 0.0;
    ros::Time last_time_;
    cv::Mat cut_img_;
    int gray_thresh_;
    int bin_thresh_;   
    int localbi_minArea_;     
    int localbi_maxArea_;
    int radius_;
    int rad_model=0;
    bool segment_start;
};

#endif // CAMERA_PROC_H
