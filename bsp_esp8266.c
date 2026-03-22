#include "bsp_esp8266.h"
#include "bsp_usart.h"
#include <stdio.h>
#include <string.h>

static char rx_buf[512];  // 用于存储接收到的数据

// ESP8266初始化
void ESP8266_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    // 配置引脚PB10（URXD）和PB11（UTXD）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    GPIO_SetBits(GPIOB, GPIO_Pin_8 | GPIO_Pin_9);  // 设置引脚
    GPIO_ResetBits(GPIOB, GPIO_Pin_9);  // 复位Wi-Fi模块
    CPU_TS_Tmr_Delay_US(1000000);  // 延时1秒
    GPIO_SetBits(GPIOB, GPIO_Pin_9);  // 释放复位引脚
    CPU_TS_Tmr_Delay_US(1500000);  // 延时1.5秒
}

// 发送AT指令并等待响应
static uint8_t SendCmd(char *cmd, char *reply, uint32_t timeout)
{
    memset(rx_buf, 0, sizeof(rx_buf));
    GSM_USART_printf("%s\r\n", cmd);  // 发送AT指令到ESP8266
    
    uint32_t t = 0;
    while (t < timeout)
    {
        if (strstr(rx_buf, reply)) return 1;
        CPU_TS_Tmr_Delay_US(10000);  // 延时10ms
        t += 10;
    }
    return 0;
}

// 启动Wi-Fi服务器
uint8_t ESP8266_StartServer(void)
{
    // 发送AT命令进行Wi-Fi模块设置
    if (!SendCmd("AT", "OK", 500)) return 0;
    if (!SendCmd("AT+CWMODE=1", "OK", 500)) return 0;  // 设置Wi-Fi模式为STA模式
    
    char cmd[80];
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
    if (!SendCmd(cmd, "OK", 8000)) return 0;  // 连接Wi-Fi，最多等待8秒
    
    // 启动TCP服务器
    if (!SendCmd("AT+CIPMUX=1", "OK", 500)) return 0;
    if (!SendCmd("AT+CIPSERVER=1,8081", "OK", 1000)) return 0;  // 启动端口8081的TCP服务器

    ESP8266_PrintIP();  // 打印Wi-Fi IP地址
    printf("WiFi server started on port 8081.\n");
    return 1;
}

// 发送数据到Wi-Fi服务器
void ESP8266_SendData(char *data)
{
    char cmd[32];
    sprintf(cmd, "AT+CIPSEND=0,%d", strlen(data));  // 设置数据长度
    if (!SendCmd(cmd, ">", 500)) {
        printf("Failed to send data command.\n");
        return;
    }
    GSM_USART_printf("%s", data);  // 通过串口发送数据
}

// 打印Wi-Fi模块的IP地址
void ESP8266_PrintIP(void)
{
    memset(rx_buf, 0, sizeof(rx_buf));
    GSM_USART_printf("AT+CIFSR\r\n");  // 查询Wi-Fi模块的IP地址
    CPU_TS_Tmr_Delay_US(1500000);  // 延时1.5秒等待响应
    printf("IP Address: %s\r\n", rx_buf);  // 打印Wi-Fi IP地址
}