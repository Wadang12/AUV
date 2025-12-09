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


float depth=20;
float distance=0;
float yaw = 0;
float pitch = 0;
float east=0;
float north=0;
uint8_t flow_direction=0;
uint8_t flow_size=0;
int fail_time=0;
uint8_t level_now=0;
int location_ok=0;

int main(int argc, char** argv) {
   ros::init(argc, argv, "serial_port");
    ros::NodeHandle n;
    Voice auv("192.168.5.224", 1011);
    auv.voice_Open();
    usleep(10000);
    //auv.voice_Time();
    
    if (auv.voice_opening == true)
    {
        usleep(5000);
        auv.voice_Time();
        auv.voice_Model(7);
        auv.voice_Level(1);
        auv.voice_recbuff(1);
    }
    else {
        ROS_ERROR_STREAM("Unable to open dock.");
        return -1;
    }
    ros::Rate loop_rate(1);
    while (ros::ok()) {
        loop_rate.sleep();
        auv.voice_set_rectime(depth);
        level_now=auv.voice_set_level(depth);
        if(fail_time>=5){
        auv.voice_Level(level_now+1);
        }
        auv.voice_depth_send(depth);
        location_ok=auv.voice_depth_rec(east,north,flow_direction,flow_size);
        if(location_ok==1){
        fail_time=0;
        }
        else{
        fail_time++;
        cout<<"定位失败次数："<<fail_time<<endl;
        return 1;
        }
    }
    return 1;
}
