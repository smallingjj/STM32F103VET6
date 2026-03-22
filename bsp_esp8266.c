#include "bsp_esp8266.h"
#include "bsp_gsm_usart.h"
#include "core_delay.h"
#include <stdio.h>
#include <string.h>

#define ESP8266_RST_PORT GPIOB
#define ESP8266_RST_PIN  GPIO_Pin_9
#define ESP8266_EN_PIN   GPIO_Pin_8

static uint8_t esp_initialized = 0;

static uint8_t wait_reply(const char *reply, uint32_t timeout_ms)
{
    uint32_t elapsed = 0;

    while (elapsed < timeout_ms)
    {
        uint8_t len = 0;
        char *buf = get_rebuff(&len);

        if ((len > 0U) && (strstr(buf, reply) != 0))
        {
            return 1;
        }

        CPU_TS_Tmr_Delay_MS(10);
        elapsed += 10;
    }

    return 0;
}

static uint8_t send_cmd(const char *cmd, const char *reply, uint32_t timeout_ms)
{
    clean_rebuff();
    GSM_USART_printf("%s\r\n", (char *)cmd);

    if (wait_reply(reply, timeout_ms))
    {
        return 1;
    }

    printf("ESP8266 timeout: %s\r\n", cmd);
    return 0;
}

void ESP8266_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = ESP8266_EN_PIN | ESP8266_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_RST_PORT, &GPIO_InitStructure);

    GPIO_SetBits(ESP8266_RST_PORT, ESP8266_EN_PIN | ESP8266_RST_PIN);
    CPU_TS_Tmr_Delay_MS(200);
    GPIO_ResetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    CPU_TS_Tmr_Delay_MS(200);
    GPIO_SetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    CPU_TS_Tmr_Delay_MS(1200);

    GSM_USART_Config();
    esp_initialized = 1;
}

uint8_t ESP8266_StartServer(void)
{
    char cmd[128];

    if (!esp_initialized)
    {
        ESP8266_Init();
    }

    if (!send_cmd("AT", "OK", 1000)) return 0;
    if (!send_cmd("ATE0", "OK", 1000)) return 0;
    if (!send_cmd("AT+CWMODE=1", "OK", 1000)) return 0;

    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
    if (!send_cmd(cmd, "WIFI GOT IP", 20000) && !wait_reply("OK", 5000)) return 0;

    if (!send_cmd("AT+CIPMUX=1", "OK", 1000)) return 0;
    send_cmd("AT+CIPSERVER=0", "OK", 1000);
    if (!send_cmd("AT+CIPSERVER=1,8081", "OK", 2000)) return 0;

    ESP8266_PrintIP();
    printf("ESP8266 server started on port 8081\r\n");
    return 1;
}

void ESP8266_SendData(char *data)
{
    char cmd[48];

    if (data == 0)
    {
        return;
    }

    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=0,%u", (unsigned int)strlen(data));
    clean_rebuff();
    GSM_USART_printf("%s\r\n", cmd);

    if (!wait_reply(">", 2000))
    {
        printf("ESP8266 CIPSEND not ready\r\n");
        return;
    }

    GSM_USART_printf("%s", data);
    if (!wait_reply("SEND OK", 3000))
    {
        printf("ESP8266 send failed\r\n");
    }
}

void ESP8266_PrintIP(void)
{
    uint8_t len = 0;

    clean_rebuff();
    GSM_USART_printf("AT+CIFSR\r\n");
    CPU_TS_Tmr_Delay_MS(800);

    printf("ESP8266 IP info:\r\n");
    printf("%s\r\n", get_rebuff(&len));
}
