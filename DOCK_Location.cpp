#include <iostream>
#include <ros/ros.h>
#include <stdio.h>
#include <string>
#include <ctime> 
#include <utils.h> 
#include<voice.h>
#include <thread>
#include <future>
#include <numeric>
#include <chrono>
using namespace std;


float depth=0;
float distance=0;
float yaw = 0;
float pitch = 0;
float east=0;
float north=0;


int main(int argc, char** argv) {
   ros::init(argc, argv, "serial_port");
    ros::NodeHandle n;
    cout<<"1"<<endl;
    Voice dock("192.168.5.231", 10060);
    cout<<"2"<<endl;
    
    dock.voice_Open();
    //dock.voice_Time();
    //dock.voice_Model(8);
    //dock.voice_Level(1);
    //dock.voice_recbuff(1);
    if (dock.voice_opening == true)
    {
        usleep(5000);
        dock.voice_Time();
        dock.voice_Model(8);
        dock.voice_Level(1);
        dock.voice_recbuff(1);
    }
    else {
        ROS_ERROR_STREAM("Unable to open dock.");
        return -1;
    }
    ros::Rate loop_rate(1);
    while (ros::ok()) {
        loop_rate.sleep();
        dock.voice_depth_rec_dock();
    }
    return 1;
	
    
}
