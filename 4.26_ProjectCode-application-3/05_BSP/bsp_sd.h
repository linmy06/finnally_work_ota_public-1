#ifndef BSP_SD_H
#define BSP_SD_H

#include "main.h"

//SD卡的初始化
int bsp_sd_init(void);

//读取SD卡 块内的数据
unsigned char bsp_sd_readblocks(unsigned int *pData, unsigned int ReadAddr, unsigned int NumOfBlocks, unsigned int Timeout);
//向 SD卡 块内写数据
unsigned char bsp_sd_writeblocks(unsigned int *pData, unsigned int WriteAddr, unsigned int NumOfBlocks, unsigned int Timeout);
//擦除 SD卡的块数据
unsigned char bsp_sd_erase(unsigned int StartAddr, unsigned int EndAddr);
//获取SD的卡的状态  ： 是否空闲 
unsigned char bsp_sd_get_card_state(void);
//获取SD卡的基本信息  //容量，总大小，块大小
void bsp_sd_get_card_info(HAL_SD_CardInfoTypeDef *CardInfo);
//获取SD卡是否 插入   0：有插SD卡   ，1：没有插SD卡
unsigned char bsp_sd_isDetected(void);



#endif /*BSP_SD_H*/

