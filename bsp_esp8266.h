#ifndef __BSP_ESP8266_H
#define __BSP_ESP8266_H

#include "stm32f10x.h"

// Wi-Fi账号密码（请更改为你自己的Wi-Fi信息）
#define WIFI_SSID     "2"     // 修改为你的Wi-Fi名字
#define WIFI_PASS     "A12345678" // 修改为你的Wi-Fi密码

// 初始化ESP8266
void ESP8266_Init(void);

// 启动ESP8266服务器
uint8_t ESP8266_StartServer(void);

// 发送数据到Wi-Fi服务器
void ESP8266_SendData(char *data);

// 打印Wi-Fi模块的IP地址
void ESP8266_PrintIP(void);

#endif