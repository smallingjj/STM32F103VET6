#ifndef __BSP_ESP8266_H
#define __BSP_ESP8266_H

#include "stm32f10x.h"

/* Replace these with your own Wi-Fi credentials. */
#define WIFI_SSID "2"
#define WIFI_PASS "A12345678"

void ESP8266_Init(void);
uint8_t ESP8266_StartServer(void);
void ESP8266_SendData(char *data);
void ESP8266_PrintIP(void);

#endif /* __BSP_ESP8266_H */
