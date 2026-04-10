#ifndef  BSP_UART_H
#define  BSP_UART_H

/***********RS232 (PA9,PA10) —— com12（串口1）******************/
int bsp_usart1_init(void);

// //串口1的重定向 宏定义 
// #define printf(...)    printf(__VA_ARGS__)   //宏替换：xprintf 替换 printf


/************4G模块(PA2,PA3) ——  (串口2)*********************/

//串口2：
//1. 轮询发送串口2的数据 (串口2数据写)
//2. 开启串口2的 接收中断 —— 接收中断回调函数中：将接收的串口数据写入环形缓冲区，最后再开启一次串口2的接收中断(触发一次会关闭)
//3. （串口2的数据读） —— 直接读取在环形缓冲区2 中的数据

//串口2的初始化
int bsp_usart2_init(void);
//串口2发送数据
int bsp_usart2_write(const unsigned char*pdata,const unsigned short length);
//串口2接收数据 (从环形缓冲区内读)  —— 接收完成中断往环形缓冲区写数据
int bsp_usart2_read( unsigned char* pdata,const unsigned int length);

//清除环形缓冲区的数据   //清除环形缓冲区2的数据
void bsp_usart2_clear(void);

/************RS485(PD8,PD10)  —— com4 （串口3）****************************/
//串口3的初始化
int bsp_usart3_init(void);
//串口3发送数据
int bsp_usart3_write(const unsigned char*pdata,const unsigned short length);
//串口3接收数据 (从环形缓冲区内读)  —— 接收完成中断往环形缓冲区写数据
int bsp_usart3_read( unsigned char* pdata,const unsigned int length);



#endif /*BSP_UART_H*/
