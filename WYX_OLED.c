#include "WYX_OLED.h"
#include "stm32f10x.h"
#include "OLED_Font.h"
#include "./dht11/bsp_dht11.h"
#include "bsp_led.h"

unsigned int mode = 1;
char Device_Type = 1;
char select_line = 1;

/*引脚配置*/
#define OLED_W_SCL(x) GPIO_WriteBit(GPIOB, GPIO_Pin_6, (BitAction)(x))
#define OLED_W_SDA(x) GPIO_WriteBit(GPIOB, GPIO_Pin_7, (BitAction)(x))

char temperature_thresholed = 50;
char humidity_threshold = 90;
char gas_threshold = 60;

// 手动报警标志
u8 manual_alarm_active = 0;

/*引脚初始化*/
void OLED_I2C_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

void OLED_I2C_Start(void)
{
    OLED_W_SDA(1);
    OLED_W_SCL(1);
    OLED_W_SDA(0);
    OLED_W_SCL(0);
}

void OLED_I2C_Stop(void)
{
    OLED_W_SDA(0);
    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

void OLED_I2C_SendByte(uint8_t Byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        OLED_W_SDA(Byte & (0x80 >> i));
        OLED_W_SCL(1);
        OLED_W_SCL(0);
    }
    OLED_W_SCL(1);
    OLED_W_SCL(0);
}

void OLED_WriteCommand(uint8_t Command)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x00);
    OLED_I2C_SendByte(Command);
    OLED_I2C_Stop();
}

void OLED_WriteData(uint8_t Data)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x40);
    OLED_I2C_SendByte(Data);
    OLED_I2C_Stop();
}

void OLED_SetCursor(uint8_t Y, uint8_t X)
{
    OLED_WriteCommand(0xB0 | Y);
    OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));
    OLED_WriteCommand(0x00 | (X & 0x0F));
}

void OLED_Clear(void)
{  
    uint8_t i, j;
    for (j = 0; j < 8; j++)
    {
        OLED_SetCursor(j, 0);
        for(i = 0; i < 132; i++)
        {
            OLED_WriteData(0x00);
        }
    }
}

void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{          
    uint8_t i;
    OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[Char - ' '][i]);
    }
    OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);
    }
}

void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)
    {
        OLED_ShowChar(Line, Column + i, String[i]);
    }
}

uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
    uint32_t Result = 1;
    while (Y--)
    {
        Result *= X;
    }
    return Result;
}

void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)                            
    {
        OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
    }
}

void OLED_ShowChinese(uint8_t Line,uint8_t Column,uint8_t num)
{
    uint8_t i;
    OLED_SetCursor((Line-1)*2,(Column-1)*16);
    for(i=0;i<16;i++)
    {
        OLED_WriteData(Font_Chinese[2*num][i]);
    }
    OLED_SetCursor((Line-1)*2+1,(Column-1)*16);
    for(i=0;i<16;i++)
    {
        OLED_WriteData(Font_Chinese[2*num+1][i]);
    }
}

void OLED_Init(void)
{
    uint32_t i;
    
    for(i=0; i<50000; i++);
    OLED_I2C_Init();
    for(i=0; i<10000; i++);
    
    OLED_WriteCommand(0xAE);
    OLED_WriteCommand(0xD5); OLED_WriteCommand(0x80);
    OLED_WriteCommand(0xA8); OLED_WriteCommand(0x3F);
    OLED_WriteCommand(0xD3); OLED_WriteCommand(0x00);
    OLED_WriteCommand(0x40);
    OLED_WriteCommand(0x8D); OLED_WriteCommand(0x14);
    OLED_WriteCommand(0xA1);
    OLED_WriteCommand(0xC8);
    OLED_WriteCommand(0xDA); OLED_WriteCommand(0x12);
    OLED_WriteCommand(0x81); OLED_WriteCommand(0xFF);
    OLED_WriteCommand(0xD9); OLED_WriteCommand(0xF1);
    OLED_WriteCommand(0xDB); OLED_WriteCommand(0x40);
    OLED_WriteCommand(0xA4);
    OLED_WriteCommand(0xA6);
    OLED_WriteCommand(0xAF);
    
    for(i=0; i<10000; i++);
    OLED_Clear();
}

void OLED_SHOW1()
{
    OLED_ShowChinese(1,1,57);
    OLED_ShowChinese(1,2,58);
    OLED_ShowChinese(1,3,59);
    OLED_ShowChinese(1,4,60);
    OLED_ShowChinese(1,5,61);
    OLED_ShowChinese(1,6,62);
    OLED_ShowChinese(1,7,63);
    OLED_ShowChinese(1,8,64);

    OLED_ShowChinese(2,1,65);
    OLED_ShowChinese(2,2,66);
    OLED_ShowChinese(2,3,27);

    OLED_ShowChinese(3,1,67);
    OLED_ShowChinese(3,2,68);
    OLED_ShowChinese(3,3,27);

    OLED_ShowChinese(4,1,69);
    OLED_ShowChinese(4,2,70);
    OLED_ShowChinese(4,3,71);
    OLED_ShowChinese(4,4,72);
    OLED_ShowChinese(4,5,27);
}

void OLED_SHOW_SET()
{
    OLED_ShowString(1, 1, "SET MODE");
    
    OLED_ShowChinese(1,3,19);
    OLED_ShowChinese(1,4,20);
    OLED_ShowChinese(1,5,21);
    OLED_ShowChinese(1,6,22);
    
    OLED_ShowString(2, 1, "TEMP:");
    OLED_ShowString(3, 1, "HUMI:");
    OLED_ShowString(4, 1, "GAS:");
    
    OLED_ShowNum(2, 10, temperature_thresholed, 2);
    OLED_ShowNum(3, 10, humidity_threshold, 2);
    OLED_ShowNum(4, 10, gas_threshold, 2);
}

extern char show_tmp;
extern char show_humi;
extern uint16_t smokeDensity;

static uint8_t last_show_tmp = 0;
static uint8_t last_show_humi = 0;
static uint8_t last_smoke = 0;
static uint8_t last_temp_th = 0;
static uint8_t last_humi_th = 0;
static uint8_t last_gas_th = 0;
static uint8_t last_mode = 0;
static uint8_t last_select_line = 0;

void line_one_show()
{
    if(mode == 1)
    {
        if(show_tmp != last_show_tmp)
        {
            OLED_ShowNum(2, 10, show_tmp, 2);
            last_show_tmp = show_tmp;
        }
    }
    else if(mode == 2)
    {
        if(temperature_thresholed != last_temp_th)
        {
            OLED_ShowNum(2, 10, temperature_thresholed, 2);
            last_temp_th = temperature_thresholed;
        }
    }
}

void line_two_show()
{
    if(mode == 1)
    {
        if(show_humi != last_show_humi)
        {
            OLED_ShowNum(3, 10, show_humi, 2);
            last_show_humi = show_humi;
        }
    }
    else if(mode == 2)
    {
        if(humidity_threshold != last_humi_th)
        {
            OLED_ShowNum(3, 10, humidity_threshold, 2);
            last_humi_th = humidity_threshold;
        }
    }
}

void line_three_show()
{
    uint8_t smoke_percent = smokeDensity / 41;
    if(mode == 1)
    {
        if(smoke_percent != last_smoke)
        {
            OLED_ShowNum(4, 10, smoke_percent, 2);
            last_smoke = smoke_percent;
        }
    }
    else if(mode == 2)
    {
        if(gas_threshold != last_gas_th)
        {
            OLED_ShowNum(4, 10, gas_threshold, 2);
            last_gas_th = gas_threshold;
        }
    }
}

void Mode_Change()
{
    if(mode != last_mode)
    {
        OLED_Clear();
        if(mode == 1)
        {
            OLED_SHOW1();
        }
        else if(mode == 2)
        {
            OLED_SHOW_SET();
        }
        last_mode = mode;
        
        last_show_tmp = 0;
        last_show_humi = 0;
        last_smoke = 0;
        last_temp_th = 0;
        last_humi_th = 0;
        last_gas_th = 0;
    }
    
    if(temperature_thresholed > 99) temperature_thresholed = 99;
    if(temperature_thresholed < 0) temperature_thresholed = 0;
    if(humidity_threshold > 99) humidity_threshold = 99;
    if(humidity_threshold < 0) humidity_threshold = 0;
    if(gas_threshold > 99) gas_threshold = 99;
    if(gas_threshold < 0) gas_threshold = 0;
}

void Select_change()
{
    if(mode == 2)
    {
        if(select_line != last_select_line)
        {
            OLED_ShowString(2, 6, "  ");
            OLED_ShowString(3, 6, "  ");
            OLED_ShowString(4, 6, "  ");
            
            switch (select_line)
            {
            case 1:
                OLED_ShowString(2, 6, ">");
                break;
            case 2:
                OLED_ShowString(3, 6, ">");
                break;
            case 3:
                OLED_ShowString(4, 6, ">");
                break;    
            }
            last_select_line = select_line;
        }
    }
}

void OLED(void)
{
    Mode_Change();
    line_one_show();
    line_two_show();
    line_three_show();
    Select_change();
}

// ==================== 报警函数 ====================

void Check_Alarm(void)
{
    uint8_t smoke_percent = smokeDensity / 41;
    uint8_t auto_alarm = 0;
    
    // 检查是否超阈值（自动报警）
    if(show_tmp > temperature_thresholed) auto_alarm = 1;
    if(show_humi > humidity_threshold) auto_alarm = 1;
    if(smoke_percent > gas_threshold) auto_alarm = 1;
    
    // 手动报警优先
    if(manual_alarm_active == 1)
    {
        LED_TURN_RED();
        bell_on();
    }
    else if(auto_alarm == 1)
    {
        LED_TURN_RED();
        bell_on();
    }
    else
    {
        LED_TURN_GREEN();
        bell_off();
    }
}