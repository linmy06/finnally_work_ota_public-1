#ifndef DRV_RS485_H
#define DRV_RS485_H

//RS485 模块的初始化
int drv_rs485_init(void);

//RS485 发送数据 (模块)
int  drv_rs485_write(const unsigned char *pdata,const unsigned int length);




#endif /*DRV_RS485__H*/
