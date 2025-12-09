#include <iostream>
#include <ros/ros.h>
#include <stdio.h>
#include <string>
#include <ctime> 
#include <voice.h> 
#include <math.h> 
using namespace std;



Voice::Voice(const std::string& ip, int port) {
   
        sockfd = utils::Socket(ip, port);
        struct timeval timeout={2,4};
        setsockopt(sockfd,SOL_SOCKET,SO_RCVTIMEO,(char *)&timeout,sizeof(struct timeval));
       
        if (sockfd == -1) {
            ROS_ERROR("Unable to connect to voice, exiting.");
            exit(EXIT_FAILURE);
        }
        
        ROS_INFO("Succeed to open tcp.");
}

Voice::~Voice() {
    close(sockfd);
}

//开启声纳网络开关，成功或已开启返回1，失败返回0
int Voice::voice_Open()
{
    if (voice_opening == false)
    {
        char sendata[1024] = { 0 };
        char recdata[1024] = { 0 };
        Send_Buffer send1;
        send1.byte_pram[0] = 0x01;
        send1.pram_length = 1;
        send1.send_data();
        send(sockfd, send1.sendbuffer, send1.length, 0);
        for (int i = 0; i < 5; i++) {
            //int n = recv(sockfd, recdata, 1024,MSG_DONTWAIT);
            int n = recv(sockfd, recdata, 1024,0);
            if (n >0)
            {
            	
                string data = std::string(recdata, n);
                size_t start = data.find("\x25\x01\x01");
                if (start != std::string::npos) 
                {
                   voice_opening = true;
                   ROS_INFO("Succeed to open Voice.");
                   return 1;
                    }
                }
        }
        ROS_INFO("Fail to open Voice.");
        return 0;
    }
    ROS_INFO("Succeed to open Voice.");
    return 1;
}


//对时，成功或已开启返回1，失败返回0
int Voice::voice_Time(){
    char sendata[1024] = { 0 };
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x03 ");
    time_t curTime = time(NULL);
    struct tm ltm;
    localtime_r(&curTime, &ltm);
    uint8_t year = ltm.tm_year - 100;
    uint8_t month = 1 + ltm.tm_mon;
    uint8_t day = ltm.tm_mday;
    uint8_t hour = ltm.tm_hour;
    uint8_t min = ltm.tm_min;
    uint8_t sec = ltm.tm_sec;
    send1.byte_pram[0] = char(year);
    send1.byte_pram[1] = char(month);
    send1.byte_pram[2] = char(day);
    send1.byte_pram[3] = char(hour);
    send1.byte_pram[4] = char(min);
    send1.byte_pram[5] = char(sec);
    cout<<(int)send1.byte_pram[0]<<endl;
     cout<<(int)send1.byte_pram[1]<<endl;
      cout<<(int)send1.byte_pram[2]<<endl;
       cout<<(int)send1.byte_pram[3]<<endl;
        cout<<(int)send1.byte_pram[4]<<endl;
         cout<<(int)send1.byte_pram[5]<<endl;
    send1.pram_length = 6;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    for (int i = 0; i < 5; i++) {
        int n = read(sockfd, recdata, 1024);
        if (n > 0)
        {
            string data = std::string(recdata, n);
            size_t start = data.find("\x25\x03");
            if (start != std::string::npos)
            {
                {
                    voice_time_check = true;
                    ROS_INFO("succeed to set time.");
                    return 1;
                }
            }
        }
        i++;
    }
    ROS_INFO("fail to set time.");
    return 0;
}

//航行器定位模式初始化
void Voice::voice_Init_Location(){
    Voice::voice_Model(7);
    Voice::voice_Level(4);
    voice_recbuff(1);
}

//坞站定位模式初始化
void Voice::voice_Init_Location_dock() {
    Voice::voice_Model(8);
    Voice::voice_Level(4);
    voice_recbuff(1);
}

//通信模式初始化
void Voice::voice_Init_Communication()
{
    Voice::voice_Model(0);
    Voice::voice_Level(4);
    voice_recbuff(1);

}

//模式配置，a=0：普通通信机，7：数据触发信标模式，8：被动测向基阵模式。成功返回1，失败返回0；
int Voice::voice_Model(uint8_t model)
{
    char sendata[1024] = { 0 };
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x02");
    send1.byte_pram[0] = (char)model;
    send1.pram_length = 1;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    for (int i = 0; i < 5; i++) {
        int n = read(sockfd, recdata, 1024);
        if (n > 0)
        {
            string data = std::string(recdata, n);
            size_t start = data.find("\x25\x02");
            if (start != std::string::npos)
            {
                if (recdata[start + 2] == (char)model) {
                    model_now = model;
                    cout<<"Succeed to set model:"<<model_now<<endl;
                    return 1;
                }
            }
        }
        i++;
    }
    ROS_INFO("Fail to set model.");
    return 0;
}



//幅度配置,默认为1。成功返回1，失败返回0；
//25米以下:1(1)   25-100:2(10)   100-500:3(10)   500-2000:4(10)   2000-4500:5(40)   4500以上:6(100)
int Voice::voice_Level(uint8_t level)
{
    
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x04");
    send1.pram_length = 1;
    uint8_t fudu = 1;
    if (level >= 6) {
        level = 6;
    }
    switch (level)
    {
    case 6:fudu = 100;
        break;
    case 5:fudu = 40;
        break;
    case 4:fudu = 10;
        break;
    case 3:fudu = 10;
        break;
    case 2:fudu = 10;
        break;
    case 1:fudu = 1;
        break;
    default:fudu = 1;
        break;
    }
    send1.byte_pram[0] = (char)fudu;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    for (int i = 0; i < 5; i++) {
        int n = read(sockfd, recdata, 1024);
        if (n > 0)
        {
            string data = std::string(recdata, n);
            size_t start = data.find("\x25\x04");
            if (start != std::string::npos)
            {
                if (recdata[start + 2] == (char)fudu) {
                    level_now = level;
                    cout<<"Succeed to set level:"<<level_now<<endl;
                   
                    return 1;
                }
            }
        }
        i++;
    }
    ROS_ERROR_STREAM("unable to set level.");
    return 0;
}

//接收增益配置,默认为1。成功返回1，失败返回0；
//25米以下:1(11)   25-100:2(11)   100-500:3(23)   500-2000:4(37)   2000-4500:5(37)   4500以上:6(37)
int Voice::voice_recbuff(uint8_t level)
{
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x05");
    send1.pram_length = 1;
    uint8_t fudu = 11;
    if (level >= 6) {
        level = 6;
    }
    switch (level)
    {
    case 6:fudu = 37;
        break;
    case 5:fudu = 37;
        break;
    case 4:fudu = 37;
        break;
    case 3:fudu = 23;
        break;
    case 2:fudu = 11;
        break;
    case 1:fudu = 11;
        break;
    default:fudu = 11;
        break;
    }
    send1.byte_pram[0] = (char)fudu;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    for (int i = 0; i < 5; i++) {
        int n = read(sockfd, recdata, 1024);
        if (n > 0)
        {
            for (int j = 0; j < n; j++)
            {
                if (recdata[j] == '\x25' && recdata[j + 1] == '\x05' && recdata[j + 2] == char(fudu)) {
                    level_now = fudu;
                    cout<<"Succeed to set receive buff:"<<level_now<<endl;
                    return 1;
                }
            }
        }
        i++;
    }
    ROS_ERROR_STREAM("unable to set receive buff.");
    return 0;
}

//根据距离配置幅度等级
int Voice::voice_set_level(float distance){
uint8_t level;
  if(distance==0)
   {level=6;}
   else if(distance<=25){
   level=1;
   }
   else if(distance<=100){
   level=2;
   }
   else if(distance<=500){
   level=3;
   }
   else if(distance<=2000){
   level=4;
   }
   else if(distance<=4500){
   level=5;
   }
   else level=6;
   voice_Level(level);
   voice_recbuff(level);
   return level;
}


//配置信标信号类型，1字节，0表示chirp，1表示控制帧，2表示数据包（默认配置为1，断电重启恢复默认）
int Voice::voice_Signal(uint8_t shape)
{
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x08");
    send1.pram_length = 1;
    send1.byte_pram[0] = (char)shape;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    for (int i = 0; i < 5; i++) {
        int n = read(sockfd, recdata, 1024);
        if (n > 0)
        {
            string data = std::string(recdata, n);
            size_t start = data.find("\x25\x08");
            if (start != std::string::npos)
            {
                if (recdata[start + 2] == (char)shape) {
                    cout<<"Succeed to set signal shape:"<<(int)shape<<endl;
                    return 1;
                }
            }
        }
        i++;
    }
    ROS_ERROR_STREAM("unable to set signal shape.");
    return 0;
}


//配置基阵信号类型，1字节，0表示chirp，1表示控制帧，2表示数据包（默认配置为2，断电重启恢复默认）
int Voice::voice_base(uint8_t shape)
{
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x09 ");
    send1.pram_length = 1;
    send1.byte_pram[0] = (char)shape;
    send(sockfd, send1.sendbuffer, send1.length, 0);
    for (int i = 0; i < 5; i++) {
        int n = read(sockfd, recdata, 1024);
        if (n > 0)
        {
            string data = std::string(recdata, n);
            size_t start = data.find("\x25\x09");
            if (start != std::string::npos)
            {
                if (recdata[start + 2] == (char)shape) {
                    ROS_INFO("Succeed to set base shape.");
                    return 1;
                }
            }
        }
        i++;
    }
    ROS_ERROR_STREAM("unable to set base shape.");
    return 0;
}

//航行器发送深度信息
int Voice::voice_depth_send(float depth)
{
   
    char recdata[1024] = { 0 };
    Send_Buffer send1;
    strcpy(send1.byte_ID, "\x10\x02\x25\x10");
    char depth_byte[5] = {0};
    utils::floatTobytes(depth, depth_byte);
    send1.byte_pram[0] = '#';
    memcpy(send1.byte_pram + 1, depth_byte, 4);
    send1.byte_pram[5] = '&';
    send1.pram_length = 6;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    ROS_INFO("已发送深度信息，当前深度为%0.2f",depth);
    return 1;
}  

//设置接收数据等候周期
int Voice::voice_set_rectime(float distance){
   struct timeval timeout;
   if(distance==0)
   {timeout={15,0};}
   else if(distance<=60){
   timeout={7,0};
   }
   else if(distance<=1500){
   timeout={9,0};
   }
   else if(distance<=3000){
   timeout={11,0};
   }
   else if(distance<=4500){
   timeout={13,0};
   }
   else{
   timeout={15,0};
   }
	setsockopt(sockfd,SOL_SOCKET,SO_RCVTIMEO,(char *)&timeout,sizeof(struct timeval));
	return 1;
}



//航行器接收位置信息
int Voice::voice_depth_rec(float east,float north,uint8_t flow_direction,uint8_t flow_size) {
    char recdata[1024] = { 0 };
    int n = read(sockfd, recdata, 1024);
    if (n > 0)
    {
        string data = std::string(recdata, n);
        size_t start = data.find("\x25\x10");
        if (start != std::string::npos)
        {
            east = utils::Byte2Float(data.substr(start + 2, 4));
            north = utils::Byte2Float(data.substr(start + 6, 4));
            flow_direction = uint8_t(recdata[start + 10]);
            flow_size = uint8_t(recdata[start + 11]);
            cout<<"东向："<<east<<endl;
            cout<<"北向:"<<north<<endl;
            cout<<"水流方向:"<<flow_direction<<endl;
            cout<<"水流速度:"<<flow_size<<endl;
            return 1;
        }
    }
    cout<<"未接受到定位信息"<<endl;
    return 0;
}

//基站接受深度，回发定位信息
int Voice::voice_depth_rec_dock()
{
    char recdata[1024] = { 0 };
    float yaw = 0;
    float pitch = 0;
    float depth = 0;
    float distance=0;
    char yaw_data[10] = { 0 };
    float east=0;
    float north=0;
    char flow_direction[2] = { 0 };
    char flow_size[2] = { 0 };
    Send_Buffer send1;
    char east_byte[10] = { 0 };
    char north_byte[10] = { 0 };
    int n = recv(sockfd, recdata, 1024,0);
    if (n > 0)
    {
        string data = std::string(recdata, n);
        size_t start = data.find("\x25\x10");
        if (start != std::string::npos)
        {
            yaw = utils::Byte2Float(data.substr(start + 2, 4));
            pitch = utils::Byte2Float(data.substr(start + 6, 4));
            depth= utils::Byte2Float(data.substr(start + 11, 4));
            ROS_INFO("Succeed to receive location.");
    distance=depth/(sin(pitch));
    east=distance/(tan(pitch))*sin(yaw);
    north=distance/(tan(pitch))*cos(yaw);
    Send_Buffer send1;
    utils::floatTobytes(east, east_byte);
    utils::floatTobytes(north, north_byte);
    strcpy(send1.byte_ID,"\x10\x02\x25\x10");
    strcpy(send1.byte_pram, east_byte);
    memcpy(send1.byte_pram + 4, north_byte, 4);
    memcpy(send1.byte_pram + 8, flow_direction, 1);
    memcpy(send1.byte_pram + 9, flow_size, 1);
    send1.pram_length = 10;
    send1.send_data();
    send(sockfd, send1.sendbuffer, send1.length, 0);
    ROS_INFO("已回复深度信息");
    cout<<"距离："<<distance<<endl;
    cout<<"东向："<<east<<endl;
    cout<<"北向:"<<north<<endl;
    return 1;
        }
    }
    cout<<"waitting"<<endl;
    return 0;
}

/*
int main(int argc, char** argv) {
    //初始化ROS节点
    ros::init(argc, argv, "serial_port");
    ros::NodeHandle n;
    Voice auv("192.168.1.125", 8010);
    auv.voice_Open();
    auv.voice_Time();
    ROS_INFO("end");
    auv.voice_Model(8);
    auv.voice_Level(1);
    auv.voice_recbuff(1);
    auv.voice_Signal(2);
    auv.~Voice();
    }
*/
