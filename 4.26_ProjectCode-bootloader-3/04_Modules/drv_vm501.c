
//4、Modules
#include "drv_vm501.h"

//5、BSP
#include "bsp_gpio.h"
#include "bsp_sw_i2c.h"
#include "bsp_uart.h"
//HAL

//c
#include <stdlib.h>  //malloc
#include <string.h>  //memcpy的头文件
#include <stdio.h>    //C语言：printf的头文件



/************根据VM501的协议写的I2C通信函数声明***************/
//单字节写
static void write_byte(const unsigned char reg,const unsigned char data);
//多字节写
static void write_bytes(const unsigned char reg,const unsigned char* pdata,const unsigned char len);
//读单字节
static unsigned char read_byte(const unsigned char reg);
//多字节读
static void read_bytes(const unsigned char reg,unsigned char* pdata,const unsigned char len);

extern void HAL_Delay(unsigned int Delay);  //外部声明
/********************************************************/

/**
 * @brief 初始化VM501 相关的引脚 （16通道高引脚，软件I2C2）
 * 
 * @return int 
 */
int vm501_init()
{
    //初始化 16 通道的引脚
    vm501_channel_gpio_init();
    //初始化 软件的I2C2
    bsp_sw_i2c2_init();  
    
    /***************测试读取寄存器部分***************/
    unsigned short data = 0;
    //模块地址寄存器  ：0x00  ,值：0x000 (2字节-16位) 
    read_bytes(0x00,(unsigned char*)&data,2);
    printf("Module Address is %#x\r\n",data);


    //设置 CM501 连接的通道 —— 某一时刻只能接 其中一个通道
    vm501_channel_enable(8);  //连接 8 通道
    HAL_Delay(1000);
    //获取传感器的频率值  //0x23
    read_bytes(0x23, (unsigned char *)&data,2);
    printf("Sensor Frequency is %d \r\n",data);
    //获取线圈电阻    //0x27
    HAL_Delay(1000);
    read_bytes(0x27, (unsigned char *)&data,2);
    printf("Sensor Resistance is %d \r\n",data);
    //获取温度值  //0x29
    HAL_Delay(1000);
    read_bytes(0x29,(unsigned char *)&data,2);
    printf("sensor Temperature is %d\r\n",data);

    return 0;
}

/**
 * @brief 读取VM501的频率值 //寄存器地址 0x23
 * 
 * @param channel   读取的通道
 * @return unsigned char  返回：读取到的频率值
 */
unsigned short vm501_read_frq(const unsigned char channel)
{
    //1、使能参数的通道
    vm501_channel_enable(channel);
    HAL_Delay(1000);
    //2、读取0x23 地址的寄存器   //获取传感器的频率值  
        unsigned short data = 0;   //存储读取的数值
    read_bytes(0x23,(unsigned char*)&data,2); //2字节数据
    //3、读取完成后关闭通道，返回读取到的数值
    vm501_channel_disable(channel);

    return data;
}

/**
 * @brief 读取VM501的电阻值 //寄存器地址 0x27
 * 
 * @param channel  读取的通道
 * @return unsigned char  返回：读取到的数据
 */
unsigned short vm501_read_res(const unsigned char channel)
{
    vm501_channel_enable(channel);
	 HAL_Delay(1000);
    //读取0x27 地址的寄存器   //线圈的电阻  
    unsigned short data = 0; 
    read_bytes(0x27,(unsigned char *)&data,2);

    vm501_channel_disable(channel);

    return data;
}


unsigned short vm501_read_temp(const unsigned char channel)
{
    vm501_channel_enable(channel);
    //读取029 地址的寄存器   //获取传感器的温度值
    unsigned short data = 0;
    read_bytes(0x29,(unsigned char *)&data,2);

    vm501_channel_disable(channel);

    return data;
}



/***********************内部静态函数**********************************/

/**
 * @brief  VM501 基于的I2C的字节写时序
 * 
 * @param reg  寄存器地址
 * @param data  写/发送的数据
 */
static void  write_byte(const unsigned char reg,const unsigned char data)
{
    //1、起始信号
    bsp_sw_i2c2_start();  
    //2、VM501的设备的地址
    bsp_sw_i2c2_write(0xA0);   //写 VM501 的I2C 的默认地址 —— 0xA0(手册写的)
    //3、寄存器的地址
    bsp_sw_i2c2_write(reg);
    //4、发送的数据
    bsp_sw_i2c2_write(data);
    //5、结束信号
    bsp_sw_i2c2_stop();
}


/**
 * @brief   多字节写数据
 * 
 * @param reg  寄存器的地址
 * @param data  发送的数据
 * @param len   发送的字节数
 */
static void write_bytes(const unsigned char reg,const unsigned char* pdata,const unsigned char len)
{
    //1、起始信号
    bsp_sw_i2c2_start();
    //2、VM501的设备的地址
    bsp_sw_i2c2_write(0xA0);  //写 VM501 的I2C 的默认地址 —— 0xA0(手册写的)
    //3、寄存器的地址
    bsp_sw_i2c2_write(reg);
    //4、循环发送多字节数据
    for(unsigned char i = 0;i< len;i++)
    {
        bsp_sw_i2c2_write(pdata[i]);  //按字节发送
    }
    //5、结束信号
    bsp_sw_i2c2_stop();
}


/**
 * @brief   VM501 读取单字节的数据
 * 
 * @param reg  寄存器地址
 * @return unsigned char    返回：读取到的单字节数据
 */
static unsigned char read_byte(const unsigned char reg)
{
    //1、起始信号
    bsp_sw_i2c2_start();
    //2、VM501的设备的地址
    bsp_sw_i2c2_write(0xA0);
    //3、寄存器的地址
    bsp_sw_i2c2_write(reg);
    //4、起始信号
    bsp_sw_i2c2_start();
    //5、设备地址 + 1
    bsp_sw_i2c2_write(0xA1);
    //6、读取数据 - 最后一位的应答信号设置为 —— 非应答信号
    unsigned char data =  bsp_sw_i2c2_read(1);
    //7、结束信号
    bsp_sw_i2c2_stop();
    //返回读取到的数据
    return data;
}


/**
 * @brief   多字节读取数据
 * 
 * @param reg  寄存器的地址
 * @param data  存储读取到的数据
 * @param leng  读取的字节数
 */
static void read_bytes(const unsigned char reg,unsigned char* pdata,const unsigned char len)
{
    bsp_sw_i2c2_start();
    bsp_sw_i2c2_write(0xA0);
    bsp_sw_i2c2_write(reg);
    bsp_sw_i2c2_start();
    bsp_sw_i2c2_write(0xA1);
    //循环读取多字节数据    （I2C是先发送高位的）
    for(unsigned char i =(len -1);i > 0; i--)  //这个1第二个参数不能填成 len！！！
    {
        pdata[i] = bsp_sw_i2c2_read(0);
    }
    pdata[0] = bsp_sw_i2c2_read(1);  //读取的最后一位 没有应答信号
    //结束信号
    bsp_sw_i2c2_stop();
}
