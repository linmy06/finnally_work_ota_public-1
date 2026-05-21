//5、BSP
#include "bsp_flash.h"

//HAL
#include "main.h"



static FLASH_EraseInitTypeDef EraseInitStruct;  //Flash 配置结构体对象


 /**
  * @brief 擦除flash
  * 
  * @param pageAddress  擦除的起始地址
  * @param nbpage       擦除的页“数量”
  * @return int 
  */

  int bsp_flash_erase(unsigned int pageAddress,unsigned short nbpage)
{
    unsigned int PAGE_Error = 0;  // 获取擦除flash的错误值
    //1、解锁
    HAL_FLASH_Unlock();
    /*********2、给Flash配置结构体成员赋值**********/
    EraseInitStruct.TypeErase    = FLASH_TYPEERASE_PAGES;   //页擦除 ： F103只支持页擦除
    EraseInitStruct.PageAddress  =  pageAddress;    //擦除的起始地址
    EraseInitStruct.NbPages      =  nbpage;         //擦除的页数量
    /************************************************/
    //3、调用HAL库的擦除函数 //参数：擦除结构体指针，错误值指针
    if(HAL_FLASHEx_Erase(&EraseInitStruct,&PAGE_Error) != HAL_OK)
    {
        HAL_FLASH_Lock();  //上锁
        return PAGE_Error; ///返回错误值
    }
    //4、擦除完成后上锁
    HAL_FLASH_Lock();
    return 0;  //返回成功
}

/**
 * @brief   Flash写入数据
 * 
 * @param address  写入的起始地址
 * @param pdata    写入的数据
 * @param length   写入的数据长度
 * @return int     返回：剩余要写入的Flash位数
 */
int bsp_flash_write(unsigned int address, unsigned char* pdata, int length)
{
    HAL_FLASH_Unlock();  
    // length = 11->pdata[11]
    // length每次减4，就有可能不会减到0
    // TypeProgram：2Byte/4Byte/8Byte->假如length是一个奇数个数，那么在这3种类型情况下
    // 都会使写数据要么写不完，要么让pdata指针越界。(避免指针越界)
    unsigned int* data = (unsigned int*)pdata;  // data[1]->pdata[3:0], data[1]=pdata[7:4]
    // data->pdata[10], 假如pdata指向的地址是内部RAM的0x20000003,那么pdata[10]的地址就是0x20000003+10
    // data的地址就是0x20000003+10

    while(length > 0)
    {
        //调用HAL库的Flash写入函数
        //1、Flash写入成功
        if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,address,*data) == HAL_OK) //这里HAL库写入的参数3不能写成成 *pdata！！，类型不对。
        {
            //参数更新 
            address = address + 4; // 写入Flash地址偏移
            length  = length - 4;  //剩余要写入的位数
            data++;  //数据指针地址偏移
        }
        //2、Flash写入失败
        else
        {
            HAL_FLASH_Lock(); //上锁
            return length;  //返回剩余要写入的Flash位数
        }
    }
    //所需写入的Flash位数全部写入完毕时
    HAL_FLASH_Lock();

    return 0;  //返回成功
}

/**
 * @brief   Flash读取数据
 * 
 * @param address  读取的起始地址
 * @param pdata    读取的数据
 * @param length   读取的数据长度
 * @return int     返回：是否成功读取
 */
int bsp_flash_read(unsigned int address,unsigned char* pdata,int length)
{
    while(length > 0)
    {
        *pdata = *(__IO unsigned char*)address;  //解引用运算符 —— 获取地址里的数据
        //参数更新
        pdata++;
        length--;
        address++;
    }
    return 0;
}

