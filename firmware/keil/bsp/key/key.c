#include "key.h"

int task=0,sure=0,shuiping=0;//任务序号，任务确认标志位
float shuiping_angle=0;
/************************************************************************************
按键检测封装
************************************************************************************/
void key_detection(void)
{
    key_plus();
    key_minus();
    key_sure();
}
/************************************************************************************
按键任务序号递增
************************************************************************************/
void key_plus(void)
{
    if (DL_GPIO_readPins(KEY_B_PORT, KEY_B_PLUS_PIN) == 0)
    {
        delay_ms(20);
        if (DL_GPIO_readPins(KEY_B_PORT, KEY_B_PLUS_PIN) == 0)
        {
            while (DL_GPIO_readPins(KEY_B_PORT, KEY_B_PLUS_PIN) == 0);
            delay_ms(20);
            if (DL_GPIO_readPins(KEY_B_PORT, KEY_B_PLUS_PIN) != 0)
            {
                if(shuiping==1)
                {
                    shuiping_angle+=0.1;
                }
                if(shuiping==0)
                {
                    task++;
                }
            }
        }
    }
}
/************************************************************************************
按键任务序号递减
************************************************************************************/
void key_minus(void)
{
    if (DL_GPIO_readPins(KEY_B_PORT, KEY_B_MINUS_PIN) == 0)
    {
        delay_ms(20);
        if (DL_GPIO_readPins(KEY_B_PORT, KEY_B_MINUS_PIN) == 0)
        {
            while (DL_GPIO_readPins(KEY_B_PORT, KEY_B_MINUS_PIN) == 0);
            delay_ms(20);
            if (DL_GPIO_readPins(KEY_B_PORT, KEY_B_MINUS_PIN) != 0)
            {
                if(shuiping==1)
                {
                    shuiping_angle-=0.1;
                }
                if(shuiping==0)
                {
                    task--;
                }
            }
        }
    }
}
/************************************************************************************
按键任务进行确认
************************************************************************************/
void key_sure(void)
{
    if (DL_GPIO_readPins(KEY_A_PORT, KEY_A_SURE_PIN) == 0)
    {
        delay_ms(20);
        if (DL_GPIO_readPins(KEY_A_PORT, KEY_A_SURE_PIN) == 0)
        {
            while (DL_GPIO_readPins(KEY_A_PORT, KEY_A_SURE_PIN) == 0);
            delay_ms(20);
            if (DL_GPIO_readPins(KEY_A_PORT, KEY_A_SURE_PIN) != 0)
            {
                sure=1;
            }
        }
    }
}

/************************************************************************************
按键任务进行确认
************************************************************************************/
void key_shuipingjiao(void)
{
    if (DL_GPIO_readPins(KEY_A_PORT, KEY_A_ANGLE_PIN) == 0)
    {
        delay_ms(20);
        if (DL_GPIO_readPins(KEY_A_PORT, KEY_A_ANGLE_PIN) == 0)
        {
            while (DL_GPIO_readPins(KEY_A_PORT, KEY_A_ANGLE_PIN) == 0);
            delay_ms(20);
            if (DL_GPIO_readPins(KEY_A_PORT, KEY_A_ANGLE_PIN) != 0)
            {
                shuiping=!shuiping;
            }
        }
    }
}