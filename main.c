#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bell.h"
#include "dsp_adc.h"
#include "WYX_OLED.h"
#include "./dht11/bsp_dht11.h"
#include "./usart/bsp_usart.h"
#include "./key/bsp_key.h"
#include <stdio.h>

extern char show_tmp;
extern char show_humi;
extern uint16_t smokeDensity;
extern char warm_lock;
extern char manual_alarm_active;

DHT11_Data_TypeDef DHT11_Data;

void Delay(uint32_t count)
{
    for (; count != 0; count--);
}

int main(void)
{
    USART_Config();                 // 调试串口配置
    
    Motor_Init();                   // 初始化电机控制（假设）
    LED_GPIO_Config();              // 初始化LED控制
    DHT11_Init();                   // 初始化DHT11传感器
    KEY_GPIO_Config();              // 初始化按键
    bell();                         // 初始化蜂鸣器
    Init_Smoke();                   // 初始化烟雾传感器
    OLED_Init();                    // 初始化OLED显示
    
    // ==================== OLED初始化 ====================
    OLED_Clear();
    Delay(500000);   // 延时等待OLED准备
    OLED_SHOW1();    // OLED显示启动画面
    
    printf("\r\n*** 毕业设计系统启动成功！OLED正常 ***\r\n");
    
    // WiFi初始化（现在已启用）
    ESP8266_Init();           // 初始化Wi-Fi模块
    ESP8266_StartServer();    // 启动Wi-Fi服务器
    
    uint32_t send_count = 0;
    
    while (1)
    {
        led_change();        // 切换LED状态
        KEY1_Scan();         // 扫描按键1
        KEY2_Scan();         // 扫描按键2
        
        OLED();              // 实时刷新OLED显示（温湿度和烟雾浓度）
        
        super_smoke();       // 检测烟雾传感器
        Warming_Scan();      // 温度监测
        // sentmessage();     // 注释掉GSM发送消息的功能
        Warm_unlock();       // 解锁温控
        
        if (DHT11_Read_TempAndHumidity(&DHT11_Data) == SUCCESS)
        {
            show_tmp = DHT11_Data.temp_int;  // 显示温度
            show_humi = DHT11_Data.humi_int; // 显示湿度
        }
        
        // 如果Wi-Fi模块成功工作，可以发送数据
        if (++send_count > 1000)  // 每经过一段时间（大约10秒钟），发送一次数据
        {
            send_count = 0;
            char message[100];
            sprintf(message, "Temperature: %d.%d C, Humidity: %d.%d %%", show_tmp, DHT11_Data.temp_deci, show_humi, DHT11_Data.humi_deci);
            ESP8266_SendData(message);  // 发送数据到Wi-Fi
        }
        
        Delay(100000);   // 延时10ms
    }
}