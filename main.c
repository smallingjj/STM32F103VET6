#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bell.h"
#include "dsp_adc.h"
#include "WYX_OLED.h"
#include "bsp_dht11.h"
#include "bsp_usart.h"
#include "bsp_esp8266.h"
#include <stdio.h>

extern char show_tmp;
extern char show_humi;
extern uint16_t smokeDensity;
extern char warm_lock;
extern char manual_alarm_active;

DHT11_Data_TypeDef DHT11_Data;

static void Delay(volatile uint32_t count)
{
    while (count--)
    {
    }
}

int main(void)
{
    uint32_t send_count = 0;

    USART_Config();

    Motor_Init();
    LED_GPIO_Config();
    DHT11_Init();
    KEY_GPIO_Config();
    bell();
    Init_Smoke();
    OLED_Init();

    OLED_Clear();
    Delay(500000);
    OLED_SHOW1();

    printf("\r\n*** Smart-home monitor booted ***\r\n");

    ESP8266_Init();
    if (!ESP8266_StartServer())
    {
        printf("ESP8266 start failed\r\n");
    }

    while (1)
    {
        led_change();
        KEY1_Scan();
        KEY2_Scan();

        OLED();

        super_smoke();
        Warming_Scan();
        Warm_unlock();

        if (DHT11_Read_TempAndHumidity(&DHT11_Data) == SUCCESS)
        {
            show_tmp = DHT11_Data.temp_int;
            show_humi = DHT11_Data.humi_int;
        }

        if (++send_count >= 1000)
        {
            char message[100];
            send_count = 0;

            sprintf(message,
                    "Temperature: %d.%d C, Humidity: %d.%d %%",
                    show_tmp,
                    DHT11_Data.temp_deci,
                    show_humi,
                    DHT11_Data.humi_deci);

            ESP8266_SendData(message);
        }

        Delay(100000);
    }
}
