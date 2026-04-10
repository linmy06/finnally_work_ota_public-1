//4、Modules
#include "drv_rs485.h"

//5、BSP
#include "bsp_uart.h"
#include "bsp_gpio.h"


//rs485初始化
int drv_rs485_init(void)
{
    rs485_con_gpio_init();  //初始化控制 rs485 模式的引脚
    return	bsp_usart3_init();   //初始化RS485的引脚 //串口3

}


/**
 * @brief   rs485 的发送数据 (模块层)
 * 
 * @param pdata 
 * @param length 
 * @return int 
 */
int  drv_rs485_write(const unsigned char *pdata,const unsigned int length)
{
    //1、设置 rs485 为发送模式
    rs485_con_set_mode(rs485_TX_mode);   //发送模式
    unsigned int len = length;   //记录剩余要发送的数据长度

    while(len != 0) //剩余要发送数据长度不为 0
    {
        unsigned short size = len;  //单次发送的数据长度
        /*********限制单次发送的个数**********/
        if(len > 0xFFFF)   //0xFFFF: 65535
        {
            size = 0xFFFF;  //0xFFFF = 65535
        }
        //若发送失败 将rs485的模式设置为 接收模式
        if(bsp_usart3_write(pdata, size) != size)
        {
            //发送失败 —— 换为 “接收”模式
            rs485_con_set_mode(rs485_RX_mode);  //接收模式
            return -1; //返回失败
        }
        /*************中间变量的更新*******/
        len   = len - size;   //剩余要发送的数据长度 = 剩余要发送的数据长度 - 单次发送的数据长度            
        pdata = pdata + size;  //数组偏移
    }
    //发送完成后 —— 变为 接收模式
    rs485_con_set_mode(rs485_RX_mode);   //接收模式

    return length;

}



int drv_rs485_read(unsigned char *pdata,const unsigned int length)
{
    //1、设置模式为 接收模式
    rs485_con_set_mode(rs485_RX_mode);  //输入/接收模式

    //2、直接返回串口3 接收的数据长度
    return bsp_usart3_read(pdata,length);
}










