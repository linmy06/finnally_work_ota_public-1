
#ifndef DRV_VM501_H
#define DRV_VM501_H





//初始化 VM501 相关的功能 ：16通道的引脚。软件I2C2

int vm501_init(void);

//读取某一通道的 传感器频率值
unsigned short vm501_read_frq(const unsigned char channel);
//读取 某一通道的 电阻值
unsigned short vm501_read_res(const unsigned char channel);
//读取 某一通道的 温度值
unsigned short vm501_read_temp(const unsigned char channel);



#endif /*DRV_VM501_H*/

