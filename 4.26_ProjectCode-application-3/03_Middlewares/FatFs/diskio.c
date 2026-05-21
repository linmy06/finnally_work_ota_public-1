/*-----------------------------------------------------------------------*/
/* Low level disk I/O module SKELETON for FatFs     (C)ChaN, 2019        */
/*-----------------------------------------------------------------------*/
/* If a working storage control module is available, it should be        */
/* attached to the FatFs via a glue function rather than modifying it.   */
/* This is an example of glue functions to attach various exsisting      */
/* storage control modules to the FatFs module with a defined API.       */
/*-----------------------------------------------------------------------*/
//改这个文件

#include "bsp_sd.h"  //HAL库的SD卡

#include "ff.h"			/* Obtains integer types */
#include "diskio.h"		/* Declarations of disk functions */ //这个是主要配置的SD关联IO底层

/* Definitions of physical drive number for each drive */
#define DEV_RAM		0	/* Example: Map Ramdisk to physical drive 0 */
#define DEV_MMC		1	/* Example: Map MMC/SD card to physical drive 1 */  //SD卡 = 驱动器1
#define DEV_USB		2	/* Example: Map USB MSD to physical drive 2 */

//FatFS的 "初始化"标志位

static unsigned char isDiskNotInited = 1;   // 1-not inited(未初始化); 0-inited(已初始化)

/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/

//获取 Fatfs 通信的的 SD卡是否空闲
DSTATUS disk_status (
	BYTE pdrv		/* Physical drive nmuber to identify the drive */
)
{
    //检测SD卡是否空闲
	int result = bsp_sd_get_card_state();     //获取SD卡当前的状态 
    if(result == 0) //0：SD卡空闲：HAL_SD_CARD_TRANSFER
    {
        return 0;
    }
	return STA_NOINIT;      
}



/*-----------------------------------------------------------------------*/
/* Inidialize a Drive     //初始化 驱动器                                              */
/*-----------------------------------------------------------------------*/
//初始化 Fatfs 相关的驱动器
DSTATUS disk_initialize (
	BYTE pdrv				/* Physical drive nmuber to identify the drive */
)
{
    //初始化 通信的 SD卡
	int result = bsp_sd_init();  //初始化SD卡     
    if(result == 0)
    {
        isDiskNotInited = 0;  //初始化标志位 改为 0 —— 已初始化
        return 0;
    }
	return STA_NOINIT; 
}



/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/

//读取 扇区内的数据    
DRESULT disk_read (
	BYTE pdrv,		/* Physical drive nmuber to identify the drive */
	BYTE *buff,		/* Data buffer to store read data */
	LBA_t sector,	/* Start sector in LBA */
	UINT count		/* Number of sectors to read */
)
{
    DRESULT res = RES_ERROR;
    uint32_t timeout = 100000;
    //读取 SD卡的 块数据   //读取SD卡的数据
    if(bsp_sd_readblocks((uint32_t*)buff,   
                       (uint32_t) (sector), 
                       count, 100000000) == 0)
    {
        // SD卡是否空闲  //获取SD卡的状态
        while(bsp_sd_get_card_state() != 0)
        {
            if (timeout-- == 0)
            {
                return RES_ERROR;
            }
        }
        res = RES_OK;
    }

    return res;
}



/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/

#if FF_FS_READONLY == 0

//写 FATFS的数据
DRESULT disk_write (
	BYTE pdrv,			/* Physical drive nmuber to identify the drive */
	const BYTE *buff,	/* Data to be written */
	LBA_t sector,		/* Start sector in LBA */
	UINT count			/* Number of sectors to write */
)
{
    DRESULT res = RES_ERROR;
    uint32_t timeout = 100000;
    //SD 写数据  //SD卡写入数据
    if(bsp_sd_writeblocks((uint32_t*)buff, 
                        (uint32_t)(sector), 
                        count, 100000000) == 0)
    {
        //获取 SD卡是否空闲
        while(bsp_sd_get_card_state() != 0)
        {
            if (timeout-- == 0)
            {
                return RES_ERROR;
            }
        }    
        res = RES_OK;
    }

    return res;
}

#endif


/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/

//FATFS 获取 SD卡的数据
DRESULT disk_ioctl (
	BYTE pdrv,		/* Physical drive nmuber (0..) */
	BYTE cmd,		/* Control code */
	void *buff		/* Buffer to send/receive control data */
)
{
    DRESULT res = RES_ERROR;
    HAL_SD_CardInfoTypeDef CardInfo; //HAL库的SD卡信息结构体

    if (isDiskNotInited) return RES_NOTRDY;

    //更具控制指令 分情况
    switch (cmd)
    {
        /* Make sure that no pending write process */
        case CTRL_SYNC :
            res = RES_OK;
            break;

        /* Get number of sectors on the disk (DWORD) */
        case GET_SECTOR_COUNT :
            bsp_sd_get_card_info(&CardInfo);    //获取SD卡内的信息
            *(DWORD*)buff = CardInfo.LogBlockNbr;
            res = RES_OK;
            break;

        /* Get R/W sector size (WORD) */
        case GET_SECTOR_SIZE :
            bsp_sd_get_card_info(&CardInfo);    //获取SD卡内的信息
            *(WORD*)buff = CardInfo.LogBlockSize; 
            res = RES_OK;
            break;

        /* Get erase block size in unit of sector (DWORD) */
        case GET_BLOCK_SIZE :
            bsp_sd_get_card_info(&CardInfo);   //获取SD卡内的信息
            *(DWORD*)buff = CardInfo.LogBlockSize/512;
            res = RES_OK;
            break;

        default: res = RES_PARERR;
    }

    return res;
}

