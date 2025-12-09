#ifndef THREAD_H
#define THREAD_H

#define PI 3.1415926

#include <iostream>
#include <pthread.h>
#include <stdio.h>
#include<opencv2/opencv.hpp>


#include <algorithm> 
#include <iomanip>   //主要是对cin,cout之类的一些操纵运算子，比如setfill,setw,setbase,setprecision等等。它是I/O流控制头文件,就像C里面的格式化输出一样.
#include <fstream>
#include <time.h>
#include <math.h>

#include <sys/socket.h>  
#include <netinet/in.h>  
#include <arpa/inet.h>  
#include <sys/types.h> 
#include <stdlib.h>  
#include <unistd.h>  
#include <errno.h>  
#include <string.h>    
#include <fcntl.h>


#include <ctime> 
#include <sys/time.h>
#include <cstdio>
#include <cstring>
#include <sys/types.h>  
#include <termios.h>    /*PPSIX 终端控制定义*/
#include <netinet/tcp.h>


#include <algorithm>
#include <sys/timeb.h>
#include <ctype.h>
#include <algorithm> 
#include <iterator> 
#include <vector>
#include <sstream>
#include <fstream>
#include<signal.h>
#include<csignal>
#include <string>
#include <string.h>
#include <unistd.h>//用于sleep
#include <cmath> // abs,fbs

using namespace std;
using namespace cv;


typedef struct{
    volatile short int voltage;      //double
    volatile short int current;
    volatile short int volume;
   // volatile int rotationSpeed;
} ElecInfo;

typedef struct {
   volatile double rx=0; 
   volatile double ry=0;
   volatile double rhead_angle=0;
   volatile double rpitch_angle=0;
}Location;


/*get the local time*/
static string GetLocalTimeWithMs(void)
{
    string defaultTime = "19700101000000000";
    try
    {
        struct timeval curTime;
        gettimeofday(&curTime, NULL);
        int milli = curTime.tv_usec / 1000;

        char buffer[80] = {0};
        struct tm nowTime;
        localtime_r(&curTime.tv_sec, &nowTime);//把得到的值存入临时分配的内存中，线程安全
        strftime(buffer, sizeof(buffer), "[%Y-%m-%d %H:%M:%S", &nowTime);

        char currentTime[84] = {0};
        snprintf(currentTime, sizeof(currentTime), "%s.%03d]", buffer, milli);

        return currentTime;
    }
    catch(const std::exception& e)
    {
        return defaultTime;
    }
    catch (...)
    {
        return defaultTime;
    }
}
typedef struct  {

}TimeStamp;






#endif
