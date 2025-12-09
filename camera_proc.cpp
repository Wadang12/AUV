#include <camera_proc.h>

// 定义一个将3D点投影到2D的函数
cv::Point2f project(const Eigen::Matrix3f& K, const Eigen::Matrix3f& R, const Eigen::Vector3f& pt3d, float height)
{
    // 使用旋转矩阵 R 和高度 height 将 3D 点转换到相机坐标系
    Eigen::Vector3f pt3d_cam = R * (pt3d + Eigen::Vector3f(0, 0, height));
    if(pt3d_cam.z()>0)
    {
        // 使用内参矩阵 K 将 3D 点投影到 2D
        Eigen::Vector3f pt2d_homogeneous = K * pt3d_cam;
        // 将齐次坐标转换为非齐次坐标并返回
        cv::Point2f pt2d(pt2d_homogeneous[0] / pt2d_homogeneous[2], pt2d_homogeneous[1] / pt2d_homogeneous[2]);

        return pt2d;
    }
    
}

// 定义一个函数，判断一个点是否在图像内
bool isPointInsideImage(const cv::Point2f& pt2d, int img_width, int img_height) {
    return pt2d.x >= 0 && pt2d.x < img_width&& pt2d.y >= 0 && pt2d.y < img_height;
}

// 图像处理节点类

    ImgProcNode::ImgProcNode(ros::NodeHandle nh)
        : it_(nh),
          img_sub_(it_.subscribe("/usb_cam/image_rect_color", 1, &ImgProcNode::imageCb, this)),
          img_cut_pub_(it_.advertise("/processed_image_cut", 1)),
          img_gray_pub_(it_.advertise("/processed_image_gray", 1)), 
          img_binary_pub_(it_.advertise("/processed_image_binary", 1)),
          img_localbi_pub_(it_.advertise("/processed_image_localbi", 1)),
        //   tcm_sub_(nh.subscribe<my_cv::TCM_Data_Msg>("/tcm_data", 1, boost::bind(&ImgProcNode::tcmCb, this, _1))),
          ec_sub_(nh.subscribe<sensor::EC_msg>("ec_data",1,boost::bind(&ImgProcNode::ecCb, this, _1))) ,
          imu_sub_(nh.subscribe<sensor::IMU_msg>("imu_data",1,boost::bind(&ImgProcNode::imuCb, this, _1))) 
          {
            last_time_ = ros::Time::now();
            loadParameters(nh); 
          }

    // 图像回调函数
    void ImgProcNode::imageCb(const sensor_msgs::ImageConstPtr& msg) {
        cv_bridge::CvImagePtr cv_ptr;
        try {
            cv_ptr = cv_bridge::toCvCopy(msg, sensor_msgs::image_encodings::BGR8);
        } catch (cv_bridge::Exception& e) {
            ROS_ERROR("cv_bridge exception: %s", e.what());
            return;
        }
        // 根据roll, pitch, yaw计算旋转矩阵R
        Eigen::Matrix3f R = (Eigen::AngleAxisf(roll_, Eigen::Vector3f::UnitX())
                             * Eigen::AngleAxisf(pitch_, Eigen::Vector3f::UnitY())
                             * Eigen::AngleAxisf(yaw_, Eigen::Vector3f::UnitZ())).matrix();
        //过程图片
        cv::Mat img_cut;
        cv::Mat img_gray;
        cv::Mat img_binary;
        cv::Mat img_localbi;
        cv::Mat img_label;
  
        // 1.视野切割
        segment(cv_ptr->image, R, img_cut);
        // 2.预处理（灰度+滤波+全局二值化）
        preProcess(img_cut, img_gray , img_binary);
        // 3.区域二值化
        localBinary(img_gray, img_binary, img_localbi);
        // 4.标注
        label(img_localbi);
        // 5.发布
        sensor_msgs::ImagePtr cut_msg = cv_bridge::CvImage(std_msgs::Header(), "bgr8", img_cut).toImageMsg();
        img_cut_pub_.publish(cut_msg);
        sensor_msgs::ImagePtr gray_msg = cv_bridge::CvImage(std_msgs::Header(), "mono8", img_gray).toImageMsg();
        img_gray_pub_.publish(gray_msg);
        sensor_msgs::ImagePtr binary_msg = cv_bridge::CvImage(std_msgs::Header(), "mono8", img_binary).toImageMsg();
        img_binary_pub_.publish(binary_msg);
        sensor_msgs::ImagePtr localbi_msg = cv_bridge::CvImage(std_msgs::Header(), "bgr8", img_localbi).toImageMsg();
        img_localbi_pub_.publish(localbi_msg);
    }

    // TCM数据回调函数
    // void tcmCb(const my_cv::TCM_Data_Msg::ConstPtr& tcm_data) {
    //     // 将角度从度转换为弧度
    //     roll_ = (tcm_data->roll_degree+10) * DEG_TO_RAD;
    //     pitch_ = tcm_data->pitch_degree * DEG_TO_RAD;
    //     yaw_ = tcm_data->heading_degree * DEG_TO_RAD;
    // }
    // IMU数据回调函数
    void ImgProcNode::imuCb(const sensor::IMU_msg::ConstPtr& imu_data) {
        // 将角度从度转换为弧度
        if (rad_model==1){
        roll_ = imu_data->roll * DEG_TO_RAD;
        pitch_ = imu_data->pitch * DEG_TO_RAD;
        yaw_ = imu_data->yaw * DEG_TO_RAD;
        }
    }
    // EC数据回调函数
    void ImgProcNode::ecCb(const sensor::EC_msg::ConstPtr& ec_data) {
        // 将角度从度转换为弧度
        if(rad_model==2){
        roll_ = ec_data->roll * DEG_TO_RAD;
        pitch_ = ec_data->pitch * DEG_TO_RAD;
        yaw_ = ec_data->yaw * DEG_TO_RAD;
        }
    }

    // 1.视野切割
    void ImgProcNode::segment(cv::Mat& img, const Eigen::Matrix3f& R, cv::Mat& cut) {
        // 相机内参
        if (segment_start==true)
        {
        float fx = 475.11071, fy = 475.11071, cx = 320, cy = 240;
        Eigen::Matrix3f K;
        K << fx, 0, cx,
            0, fy, cy,
            0, 0, 1;

        std::vector<Eigen::Vector3f> circle_points;
        float img_radius = 400;
        float camera_height = 100;
        float radius = img_radius * camera_height / fy;

        // 生成圆上的点
        for (float theta = 0; theta < 2 * PI; theta += 0.01) {
            float x = radius * cos(theta);
            float y = radius * sin(theta);
            circle_points.push_back(Eigen::Vector3f(x, y, 0));
        }

        std::vector<cv::Point> projected_points;

        // 投影3D点到图像
        for (const auto& pt3d : circle_points) {
            cv::Point2f pt2d = project(K, R, pt3d, camera_height);
            projected_points.push_back(cv::Point(pt2d.x + img_radius, pt2d.y + img_radius));
        }

        // 创建一个新的大图像
        cv::Mat circle_img = cv::Mat::zeros(img.rows + 2 * img_radius, img.cols + 2 * img_radius, img.type());

        // 在大图像上画圆
        cv::polylines(circle_img, projected_points, false, cv::Scalar(255, 0, 255), 5);

        // 创建掩码
        cv::Mat mask = cv::Mat::zeros(img.rows + 2 * img_radius, img.cols + 2 * img_radius, CV_8UC1);
        cv::fillPoly(mask, std::vector<std::vector<cv::Point>>{projected_points}, cv::Scalar(255));

        // 将原始图像复制到新的大图像的中心
        cv::Rect roi_rect(img_radius, img_radius, img.cols, img.rows);
        img.copyTo(circle_img(roi_rect));

        // 使用大图像更新原始图像
        cv::Mat intersection;
        cv::bitwise_and(circle_img, circle_img, intersection, mask);

        // 将结果从大图像复制到原始图像
        //intersection(roi_rect).copyTo(img);
        intersection(roi_rect).copyTo(cut);
        }
        else cut=img;
    
    }
    // 2.预处理(灰度+滤波+全局二值化)
    void ImgProcNode::preProcess(cv::Mat& img,cv::Mat& gray,cv::Mat& binary) {
        //2.1转为灰度图
        cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
        //2.2将灰度值低于50的像素变为黑色
        for (int i = 0; i < gray.rows; i++) {
            for (int j = 0; j < gray.cols; j++) {
                if (gray.at<uchar>(i, j) < gray_thresh_) {
                    gray.at<uchar>(i, j) = 0;
                }
            }
        }
        //2.3滤波
        cv::medianBlur(gray, gray, 9);
        //2.4全局二值化
        cv::threshold(gray, binary, bin_thresh_, 255, cv::THRESH_BINARY);
    }
    // 3.区域二值化
void ImgProcNode::localBinary(cv::Mat& gray, cv::Mat& binary, cv::Mat& localbi)
{   
    std::vector<std::vector<cv::Point>> contours;

    localbi = cv::Mat::zeros(gray.size(), CV_8UC3);
    findContours(binary, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);
    for (auto& contour : contours) {
        if (contourArea(contour) > localbi_minArea_) {
            
            // 创建一个掩码，只包含当前轮廓
            cv::Mat mask = cv::Mat::zeros(gray.size(), CV_8U);
            drawContours(mask, std::vector<std::vector<cv::Point>>{contour}, -1, cv::Scalar(255), -1);
            
            // 使用掩码对灰度图像进行乘法操作
            cv::Mat maskedGray = cv::Mat::zeros(gray.size(), gray.type());
            gray.copyTo(maskedGray, mask);
            
            for (int t = 255; t >= bin_thresh_; t--) {
                cv::Mat subBinary;
                threshold(maskedGray, subBinary, t, 255, cv::THRESH_BINARY);

                std::vector<std::vector<cv::Point>> subContours;
                findContours(subBinary, subContours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

                // 找到面积最大的轮廓
                double maxArea = 0;
                std::vector<cv::Point> maxContour;
                for (auto& sc : subContours) {
                    double area = contourArea(sc);
                    if (area > maxArea) {
                        maxArea = area;
                        maxContour = sc;
                    }
                }

                if (maxArea > localbi_maxArea_) {
                    drawContours(subBinary, std::vector<std::vector<cv::Point>>{maxContour}, -1, cv::Scalar(255), -1);  // 填补轮廓
                    
                    cv::Mat colorSubBinary;
                    cv::cvtColor(subBinary, colorSubBinary, cv::COLOR_GRAY2BGR);
                    colorSubBinary.copyTo(localbi, mask);

                    // 计算质心并标注
                    cv::Moments m = moments(maxContour);
                    cv::Point center(static_cast<int>(m.m10 / m.m00), static_cast<int>(m.m01 / m.m00));
                    circle(localbi, center, radius_, cv::Scalar(255,0,0), -1);
                    break;
                }
            }
        }
    }
}


    // 标注（光点+FPS+角度信息）
    void ImgProcNode::label(cv::Mat& img) {
        ros::Time current_time = ros::Time::now();
        // 计算FPS
        double fps = 1.0 / (current_time - last_time_).toSec();
        last_time_ = current_time;

        // 显示FPS
        std::stringstream ss;
        ss << "FPS: " << std::fixed << std::setprecision(2) << fps;
        cv::putText(img, ss.str(), cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 0), 2);

        // 显示角度
        ss.str("");
        ss << "Roll: " << roll_ * RAD_TO_DEG << ", Pitch: " << pitch_ * RAD_TO_DEG << ", Yaw: " << yaw_ * RAD_TO_DEG;
        cv::putText(img, ss.str(), cv::Point(10, 60), cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 0), 2);
    }

    void ImgProcNode::loadParameters(const ros::NodeHandle& nh) {
        // Load parameters with default values if not found
        nh.param("gray_thresh", gray_thresh_, 100);
        nh.param("bin_thresh", bin_thresh_, 100);
        nh.param("limit_min", localbi_minArea_, 1000);
        nh.param("limit_max", localbi_maxArea_, 500);
        nh.param("radius", radius_, 4);
        nh.param("rad_model",rad_model,0);
        nh.param("segment_start",segment_start,false);
    }


int main(int argc, char** argv) {
    // 初始化ROS节点
    ros::init(argc, argv, "image_processor");
    ros::NodeHandle nh;
    ImgProcNode ipn(nh);
    // 进入ROS主循环
    ros::spin();
    return 0;
}
