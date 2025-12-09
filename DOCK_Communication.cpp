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

int main(int argc, char** argv) {
   ros::init(argc, argv, "serial_port");
    ros::NodeHandle n;
    Voice dock("192.168.5.224", 1011);
    dock.voice_Init_Communication();
    return 1;
    }
