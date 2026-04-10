
//5、BSP
#include "bsp_sw_i2c.h"  //软件I2C

//HAL
#include "main.h"

/***************************宏替换***************************************/
/**************************SDA,SCL 引脚的宏替换**************************/
#define I2C2_SCL_PIN        GPIO_PIN_10     //10
#define I2C2_SDA_PIN        GPIO_PIN_11     //11

#define I2C2_PORT           GPIOB   //B端口
/*****************************宏替换函数******************************/
// //读取SDA的电平
#define SDA_READ()          HAL_GPIO_ReadPin(I2C2_PORT, I2C2_SDA_PIN) 

#define SCL_LOW()           HAL_GPIO_WritePin(I2C2_PORT, I2C2_SCL_PIN, GPIO_PIN_RESET)   
#define SCL_HIGH()           HAL_GPIO_WritePin(I2C2_PORT, I2C2_SCL_PIN, GPIO_PIN_SET)
#define SDA_LOW()           HAL_GPIO_WritePin(I2C2_PORT, I2C2_SDA_PIN, GPIO_PIN_RESET)
#define SDA_HIGH()           HAL_GPIO_WritePin(I2C2_PORT, I2C2_SDA_PIN, GPIO_PIN_SET)

/**********************************************************/



//初始化 软件I2C2的 引脚 —— 开漏输出  (PB10,PB11)
void bsp_sw_i2c2_init()
{
    GPIO_InitTypeDef GPIO_InitStruct;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    //初始化 —— 拉高SDA和SCL的电平
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_10 | GPIO_PIN_11, GPIO_PIN_SET); //初始化为高电平
    
    /**********给GPIO的结构体成员赋值************/
    GPIO_InitStruct.Mode   = GPIO_MODE_OUTPUT_OD;   //开漏输出 —— 无法输出高电平（MOS管不会导通）实际是外部上拉电阻拉高电平
    GPIO_InitStruct.Pull   = GPIO_PULLUP;   //上拉 (引脚的初始电平上拉)
    GPIO_InitStruct.Speed  = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Pin    = GPIO_PIN_10 | GPIO_PIN_11;   //10,11 号引脚
    //调用HAL库初始化引脚
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}


/**
 * @brief   软件I2C2 的开始信号： 在SCL为高电平期间，SDA由高到低
 * 
 */
void bsp_sw_i2c2_start(void)
{
    //1、先拉低SCL，保证SDA的变化不会错误触发START/STOP  假设现在SCL为高电平，执行SDA_HIGHT 可能会错误以为是结束信号
    SCL_LOW();
    SDA_HIGH();
    //2、SCL切换到高电平期间，SDA变为低电平
    SCL_HIGH();
    SDA_LOW(); 
}


/**
 * @brief 软件I2C2 的结束信号： 在SCL为高电平期间，SDA由低到高
 * 
 */
void bsp_sw_i2c2_stop(void)
{
    //1、先拉低SCL，保证SDA的变化不会错误触发START/STOP 
    SCL_LOW();
    SDA_LOW();
    //2、在SCL为高电平期间，SDA由低电平变为高电平
    SCL_HIGH();
    SDA_HIGH();
}



/**
 * @brief  //软件I2C 发送数据 (一次发8位)
 * 
 * @param data  要发送的I2C的数据  
 * @return unsigned char  最后一位读取的应答信号电平(0:应答信号,1:非应答信号)
 */
unsigned char bsp_sw_i2c2_write(unsigned char data)
{
     // 8个时钟发送一个字节的“8个”bit，从“高bit”到“低bit”依次发送 —— 一次发8位
     //循环发送/写8位的数据  （每次写最高位后移位）
     for(char i = 0;i< 8;i++)
     {
        //1、拉低SCL 给 SDA改数据
        SCL_LOW();
        /*************根据位设置SDA的电平*******************/
        if(data & 0x80)  //最高位为“1”
           SDA_HIGH(); //拉高SDA
        else   //最高位为 “0”
            SDA_LOW(); //拉低SDA
        /***********************************************/
        data = data << 1;  //数据左移一位，低位补0
        SCL_HIGH();  //发送完后拉高 SCL等待读取数据
     }
     //第9个时钟周期，读取SDA的电平判断得到的是否是 “应答信号”
     SCL_LOW();   //先拉低SCL改 SDA电平
     SDA_HIGH();  // 释放对SDA的控制权以便读取SDA被外部改变的电平 （开漏输出- 高电平MOS管不导通(释放SDA控制权)）
     
     //SCL重新拉高准备读取SDA的电平    
     SCL_HIGH();  

     return SDA_READ(); //返回：SDA读取到的电平
}


/**
 * @brief   软件I2C读取数据
 * 
 * @param isAck  是否产生接收应答信号 (0:提供应答信号，1：提供非应答信号)
 * @return unsigned char  返回：读取到的I2C的数据
 */
unsigned char bsp_sw_i2c2_read(unsigned char isAck)
{
    SCL_LOW();// 是为了避免产生一个开始信号或者停止信号 (SCL为高电平时，SDA有变化—— 开启/停止的控制信号)
    SDA_HIGH();  //释放 设备对SDA的控制权 
    unsigned char data = 0;  //存储接收的I2C数据

    for(char i = 0; i< 8;i++)    //这个循环的2个参数不能为 len
    {
   SCL_LOW();   //SCL低电平期间 -》给SDA改变数据
        SCL_HIGH();   //SCL高电平期间 -》读取SDA的电平数据
        data <<= 1; // 先将原来的数据按位移到高位，留出最低位保存新的逻辑电平数据
        data |= SDA_READ();   // 将新的逻辑电平数据保存到数据的最高位 (读取SDA上的数据电平)
    }
    //第9个时钟源内：根据参数控制给 应答信号 / 非应答信号
    SCL_LOW();   //拉低SCL给SDA变化
    //根据参数改变： 应答位的电平
    (isAck == 0)?SDA_LOW():SDA_HIGH();
    SCL_HIGH();

    //返回读取到的数据
    return data;
}
