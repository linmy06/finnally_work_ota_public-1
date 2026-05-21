#ifndef BSP_SW_I2C_H
#define BSP_SW_I2C_H

//“软件I2C”： 用GPIO的电平变化模拟I2C的电平变化  —— I2C2 
//VM501 的I2C协议和 AT24C02 的协议相同(软件I2C) —— 用的时I2C2 配置PB10，PB11的SCL，SDA引脚

//I2C的核心特点：“数据变化时”  SDA 只能在 SCL为低电平的时候 改变

//初始化 SCL，SDA的引脚 —— 开漏输出
void bsp_sw_i2c2_init(void);

//软件I2C的 起始信号
void bsp_sw_i2c2_start(void);

//软件I2C的 接收信号
void bsp_sw_i2c2_stop(void);

//软件I2C的 发送信号
unsigned char bsp_sw_i2c2_write(unsigned char data);
//软件I2C的 接收数据 //参数控制给：应答/非应答信号
unsigned char bsp_sw_i2c2_read(unsigned char isAck);



#endif /*BSP_SW_I2C_H*/
