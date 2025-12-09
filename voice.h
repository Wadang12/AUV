#ifndef VOICE_H
#define VOICE_H
#include "ros/ros.h"
#include "utils.h"           // 确保utils.h在正确的位置
#include <string>
#include <unistd.h>
#include <vector>
#include <sstream>
#include <iomanip>
#include <sys/socket.h>      // 添加这一行
#include <algorithm>
#include <iterator>
#include <cctype>
#include <iostream>
#include <stdio.h>
#include <ctime> 
using namespace std;


class Voice {

public:

    bool voice_opening = false;
    bool voice_time_check = false;
    //深度值
    float depth;
    //距离值
    float distance;
    int send_level = 4;
    //当前模式
    int model_now;
    //当前幅度
    int level_now = 100;
    //当前增益
    int buff_now = 58;

    Voice(const std::string& ip, int port);
    ~Voice();
    int sockfd;
    int voice_Open();
    int voice_Time();
    void voice_Init_Location();
    void voice_Init_Communication();
    int voice_Model(uint8_t model=0);
    int voice_Level(uint8_t level = 1);
    int voice_recbuff(uint8_t level = 1);
    int voice_Signal(uint8_t shape);
    int voice_base(uint8_t shape);
    int voice_depth_send(float depth);
    int voice_depth_rec(float east, float north, uint8_t flow_direction, uint8_t flow_size);
    int voice_depth_rec_dock();
    int voice_set_rectime(float distance);
    int voice_set_level(float distance);
    void voice_Init_Location_dock();
    struct Send_Buffer
    {
        char byte_head[5] = "\xaa\xBB";
        char byte_version[2] = { 0x01 };
        char byte_length[3] = { 0 };
        char byte_from[2] = { 0x00 };
        char byte_to[2] = { 0x25 };
        char byte_ID[5] = "\x10\x02\x25\x01";
        char byte_pram[1024] = { 0 };
        int pram_length;
        char byte_check[2] = { 0 };
        char byte_final[3] = "\xee\xff";
        char sendbuffer[1024] = { 0 };
        int length = 0;
        char* send_data() {
            uint16_t total_length = 14 + pram_length;
            utils::uint16Tobytes(total_length, byte_length);
            strcpy(sendbuffer, byte_head);
            length = strlen(sendbuffer);
            memcpy(sendbuffer + length, byte_version, 2);
            length += 1;
            memcpy(sendbuffer + length, byte_length, 3);
            length += 2;
            memcpy(sendbuffer + length, byte_from, 2);
            length += 1;
            memcpy(sendbuffer + length, byte_to, 2);
            length += 1;
            memcpy(sendbuffer + length, byte_ID, 5);
            length += 4;
            memcpy(sendbuffer + length, byte_pram, pram_length);
            length += pram_length;
            byte_check[0] = sendbuffer[0];
            for (int i = 1; i < length; i++) {
                byte_check[0] ^= sendbuffer[i];
            }
            memcpy(sendbuffer + length, byte_check, 2);
            length += 1;
            memcpy(sendbuffer + length, byte_final, 3);
            length += 2;
            return sendbuffer;
        }
    }send_buffer;
};
#endif // VOICE_H
