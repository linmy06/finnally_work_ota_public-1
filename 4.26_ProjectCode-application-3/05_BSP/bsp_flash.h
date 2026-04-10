#ifndef BSP_FLASH_H
#define BSP_FLASH_H

//“页”Flash操作 
// page 255(最后一页) —— 写VM501的设置AT信息 —— 4G模组
//page 前面的page 用于 OTA的程序设计：bootloader，app，backup

//Flash的擦除 (页擦除—— fF103 只有页擦除)
int bsp_flash_erase(unsigned int pageAddress,unsigned short nbpage);
//Flash写入
int bsp_flash_write(unsigned int address, unsigned char* pdata, int length);
//Flash读取
int bsp_flash_read(unsigned int address,unsigned char* pdata,int length);



#endif /*BSP_FLASH_H*/
