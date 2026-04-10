#ifndef BSP_I2C_H
#define BSP_I2C_H

typedef enum 
{
    I2C2_TX_NO_REQUEST = 0,   //I2C2 不需要发送
    I2C2_TX_REQUEST   = 1,    //I2C2 需要发送
}I2C2_txcplt_status_t;

typedef enum 
{
    I2C2_RX_NO_REQUEST = 0,   //I2C2 不需要发送
    I2C2_RX_REQUEST   = 1,    //I2C2 需要发送
}I2C2_rxcplt_status_t;



/***************外部看门狗(I2C1)*******************/
//初始化
int bsp_i2c1_init(void);
//主机发送数据
int bsp_i2c1_write(const unsigned char address,const unsigned char* data,const unsigned short length);
//主机接收数据
int bsp_i2c1_read(const unsigned char address,unsigned char* data,const unsigned short length);

/****************VM501-振弦模组(I2C2)*********************/
//

//I2C2 的初始化
int bsp_i2c2_init(void);
//I2C2的 中断发送
int bsp_i2c2_write(const unsigned char address,const unsigned char* data,const unsigned short length);
//I2C2 的中断接收
int bsp_i2c2_read(const unsigned char address,unsigned char* data,const unsigned short length);



#endif /*BSP_I2C_H*/

