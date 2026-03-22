#include "bsp_key.h"
#include "WYX_OLED.h"
#include "bell.h"
#include "bsp_led.h"

extern u8 manual_alarm_active;  // ??????(?WYX_OLED.c???)

void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    
    // KEY1 (PA0)
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    // KEY2 (PC13)
    RCC_APB2PeriphClockCmd(KEY2_GPIO_CLK, ENABLE);
    GPIO_InitStruct.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStruct);
}

extern int mode;
extern char select_line;
u8 Key_State_2 = key_check;
u8 Key_State_1 = key_check;
u8 TimeCont_1 = 0;
u8 TimeCont_2 = 0;

uint8_t scan()
{
    if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 1)
    {
        while(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 1);
        return 1;
    }
    else return 0;
}

extern char temperature_thresholed;
extern char humidity_threshold;
extern char gas_threshold;
extern char Warm_state;
extern char warm_lock;	
char lock_bell = 0;

void KEY1_Scan(void)
{
    static u8 lock = 0;
    switch (Key_State_1)
    {
    case key_check:
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            Key_State_1 = key_confirm;
        }
        TimeCont_1 = 0;
        lock = 0;
        break;
        
    case key_confirm:
        if(GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            if(GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
            {
                lock = 1;
                TimeCont_1++;
            }
        }
        else
        {
            if(lock)
            {
                if(TimeCont_1 > 50)  // ??(?1?)
                {
                    // ========== ?? KEY1:????(????????)==========
                    if(manual_alarm_active == 0)
                    {
                        LED_TURN_RED();
                        bell_on();
                        manual_alarm_active = 1;
                    }
                    else
                    {
                        LED_TURN_GREEN();
                        bell_off();
                        manual_alarm_active = 0;
                    }
                    // ========================================================
                    TimeCont_1 = 0;
                }
                else  // ??
                {
                    if(lock_bell == 1)
                    {
                        bell_off();
                        lock_bell = 0;
                    }
                    if(warm_lock == 2)
                    {
                        warm_lock = 3;
                        bell_off();
                    }
                    // ??:??????????
                    if(mode == 2)
                    {
                        switch(select_line)
                        {
                            case 1:
                                temperature_thresholed += 5;
                                if(temperature_thresholed > 99) temperature_thresholed = 99;
                                break;
                            case 2:
                                humidity_threshold += 5;
                                if(humidity_threshold > 99) humidity_threshold = 99;
                                break;
                            case 3:
                                gas_threshold += 10;
                                if(gas_threshold > 99) gas_threshold = 99;
                                break;
                        }
                        OLED_Clear();
                        OLED_SHOW_SET();
                    }
                    TimeCont_1 = 0;
                }
                Key_State_1 = key_release;
            }
            else
            {
                Key_State_1 = key_check;
            }
        }
        break;
        
    case key_release:
        if(GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_OFF)
        {
            Key_State_1 = key_check;
        }
        break;
        
    default:
        break;
    }
}

void KEY2_Scan(void)
{
    static u8 lock = 0;
    switch (Key_State_2)
    {
    case key_check:
        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            Key_State_2 = key_confirm;
        }
        TimeCont_2 = 0;
        lock = 0;
        break;
        
    case key_confirm:
        if(GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            if(GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
            {
                lock = 1;
                TimeCont_2++;
            }
        }
        else
        {
            if(lock)
            {
                if(TimeCont_2 > 50)  // ??
                {
                    mode++;
                    if(mode > 2) mode = 1;
                    OLED_Clear();
                    if(mode == 1) OLED_SHOW1();
                    else if(mode == 2) OLED_SHOW_SET();
                    TimeCont_2 = 0;
                }
                else  // ??
                {
                    if(mode == 2)
                    {
                        select_line++;
                        if(select_line > 3) select_line = 1;
                        OLED_Clear();
                        OLED_SHOW_SET();
                    }
                    TimeCont_2 = 0;
                }
                Key_State_2 = key_release;
            }
            else
            {
                Key_State_2 = key_check;
            }
        }
        break;
        
    case key_release:
        if(GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_OFF)
        {
            Key_State_2 = key_check;
        }
        break;
        
    default:
        break;
    }
}

uint8_t Key_Scan(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    if(GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
    {
        while(GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON);
        return KEY_ON;
    }
    else return KEY_OFF;
}