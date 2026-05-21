
//2、Protocols
#include "mqtt.h"
#include "log.h"

//3、Midd
#include "cJSON.h"   //JSON格式
#include "ff.h"   //文件系统
//4、Modules
#include "drv_config.h"    
#include "drv_rx8111ce.h"  //RTC
#include "drv_net.h"   //4G模块
#include "drv_vm501.h"   //振弦采集仪
//5、BSP
#include "bsp_flash.h"   
#include "bsp_adc.h"  //adc测量电源电压
//C
#include <stdio.h>
#include <stdlib.h>
#include <string.h>



/***************静态函数的声明********************/
// // 设备 “解析” 的 “回应"信号   —— “设备”发布主题4
// static void publish_param_response(char * set_ack);

// // 设备 “指令” 的 “回应”信号   —— “设备” 发布主题5
// static void publish_comand_response(char* rep);


extern void HAL_Delay(unsigned int ms);   //外部声明  - 加适量延时，避免消息间粘包
/**********************************/








/*****设备的上下线********/
// {
// "device": "4545612348578",
// "username": "xxxxx",
//  "action": "online"/"offline"
// }


/**
 * @brief 发布 上线/下线 的消息报文(发布的报文信息)    //主题：/device/client_connect_action  -1 
 * 
 * @param action  “online” or “offline”  ：上下线的动作
 */
void publish_connect_action(const char* action)
{
    cJSON* root = cJSON_CreateObject();  //创建JSON对象
    if(root == NULL)    return;

    MQTTParm_t client = drv_read_mqtt(); //获取MQTT相关的信息
    //添加 device 字段
    cJSON_AddStringToObject(root,"device",client.clientid); //设备的id
    //添加 “username” 字段
    cJSON_AddStringToObject(root,"username",client.username);
    //添加“action”字段
    cJSON_AddStringToObject(root,"action",action); //参数设置 - 上下线的动作

    //输出整体的 JSON文本
    char *str = cJSON_Print(root);
    if(root == NULL)
    {
        cJSON_Delete(root); //释放 root的动态内存
        return;
    }
    //发布MQTT的信息 ：
    mqtt_publish_msg(1,str); 
    HAL_Delay(500);     //  —— 发布数据加延时 - 避免报文的粘包    
    LogRecord(LOG_DEBUG, str);   
    free(str);  //用完后 释放 发送数据的数值 —— 避免栈溢出
    cJSON_Delete(root);   //释放掉 CJSON的根对象  //这里不能用 CJSON_free - 这个只是删除单指针的，不能完全删除
}




// {
// "device": "user01",
// "fileName": "xxx.bin",
// "fileLength”: 65536,
// "version": ".0.1"
// }


/**
 * @brief      解析/sys/ota/upgrade的报文  —— 解析上位机发来的报文  //主题：/sys/ota/upgrade  —— 上位机发来的
 * 
 * @param payload  输入的 JSON字符串(报文)
 */
void parse_ota_upgrade(const char* payload)
{
    LogRecord(LOG_DATA,payload);  //将 输入的JSON字符串 写入SD卡的文件系统

    //1、解析 JSON字符串 -》 JOSN树对象
    cJSON *root = cJSON_Parse(payload);
    if(root == NULL)    return;
    //2、获取 JSON的字段  
    cJSON *device = cJSON_GetObjectItem(root,"device");
    cJSON *filename = cJSON_GetObjectItem(root,"fileName");
    cJSON *filelength = cJSON_GetObjectItem(root,"fileLength");
    cJSON *version = cJSON_GetObjectItem(root,"version");
    if(device == NULL || filename == NULL || filelength == NULL || version == NULL)
    {
        cJSON_Delete(root);
        return;
    }
    //3、获取JSON的数据
    //device
    MQTTParm_t client = drv_read_mqtt();
    char* id = cJSON_GetStringValue(device); //设备的 device
    //id,usname 不能为空，  id的字符串值要为"all" 也要和读取的mqtt参数一致
    if((id == NULL)||(strstr(id,"all") == 0 && strstr(id,client.clientid) == 0))
    {
        cJSON_Delete(root);
        return;
    } 
    //fileName
    char* fn = cJSON_GetStringValue(filename);
    //fileLength
    int fl = cJSON_GetNumberValue(filelength);
    //version
    char* ver  = cJSON_GetStringValue(version);
    if(fn == NULL|| ver == NULL)
    {
        cJSON_Delete(root);
        return;
    }

    /************升级的结构体变量****************/
    UpgradeInfo_t upgrade = {0};
    /***************给成员赋值*******************/
    //数组赋值
    strcpy(upgrade.filename,fn);   //升级包的名字 //xx.bin
    strcpy(upgrade.version, ver);   //固件的信息

    upgrade.filelength = fl;   //固件的大小
    /****************************************/
    drv_save_upgrade_info(upgrade);
    cJSON_Delete(root);  //不要用 CJSON_free  
}


// {
// "device": "user01"
// }


/**
 * @brief   "设备" 主动 请求固件    //主题：/device/ota/firmware/request - 6
 * 
 */
void publish_ota_request(void)
{
    cJSON* root =cJSON_CreateObject();
    if(root == NULL) return;

    //获取MQTT的参数
    MQTTParm_t client = drv_read_mqtt();

    //添加 “device” 字段
    cJSON_AddStringToObject(root,"device", client.clientid);

    /***************输出 CJSON字符串***************/
    char *str = cJSON_Print(root);   //JSON字符串
    if(str == NULL)
    {
        cJSON_Delete(root);
        return;
    }
    //发布设备的主题6
    mqtt_publish_msg(6,str);
    HAL_Delay(500);
    //记录日志信息
    LogRecord(LOG_DEBUG,str);
    //最后释放掉占用的栈空间 —— 避免栈溢出导致程序卡死
    free(str);
    cJSON_Delete(root);
}


// {
// "device": "user01",
// "filename": "xxx.bin",
// "size": 512,
// "offset": 2
// }


/**
 * @brief   // 设备端“请求下载”OTA升级的数据   主题：/device/ota/firmware/download/request  —— 7
 * 
 * @param filename  升级文件的名字
 * @param size      升级文件的大小
 * @param offset    下次数据的地址偏移
 */
void publish_ota_download_request(const char* filename,unsigned int size,unsigned int offset)
{
    cJSON* root =cJSON_CreateObject();
    if(root == NULL) return;

    //获取MQTT的参数
    MQTTParm_t client = drv_read_mqtt();

    //添加 “device”字段
    cJSON_AddStringToObject(root,"device",client.clientid);
    //添加 “filename”字段
    cJSON_AddStringToObject(root,"filename",filename);
    //添加“size”字段
    cJSON_AddNumberToObject(root,"size",size);
    //添加“offset”字段
    cJSON_AddNumberToObject(root,"offset",offset);

    /************输出JSON字符串*************/
    char *str = cJSON_Print(root);
    if(str == NULL)
    {
        cJSON_Delete(root);
        return;
    }
    //发布设备的主题7
    mqtt_publish_msg(7,str);
    HAL_Delay(500);
    //记录日志信息
    LogRecord(LOG_DEBUG,str);
    //最后释放掉占用的栈空间 —— 避免栈溢出导致程序卡死
    free(str);
    cJSON_Delete(root);
}



/**********************固化数据的处理**************************/
//crc32 —— 数据校验算法，用于检测 数据在传输中是否 发生错误(CRC32的速查表-只用开始时调用一次)

#define CRC32_POLYNOMIAL 0xEDB88320         // 标准 CRC32 反转多项式（IEEE）  

static unsigned int crc32_table[256];    //
// 生成CRC32查找表  —— 软件生成
void generate_crc32_table(void)
{
    unsigned int crc;
    for (int i = 0; i < 256; i++)
    {
        crc = i;
        for (int j = 0; j < 8; j++)
        {
            if (crc & 1)
            {
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            }
            else
            {
                crc >>= 1;
            }
        }
        crc32_table[i] = crc;
    }
}

// 计算CRC32的值  —— 获取 crc32的数值(直接计算 内存中的数据)
unsigned int get_crc32(const unsigned char *data, unsigned int length)
{
    unsigned int crc = 0xFFFFFFFF;    
    for (size_t i = 0; i < length; i++)
    {
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i]) & 0xFF];
    }
    return crc ^ 0xFFFFFFFF;
}


/**
 * @brief  crc32 校验 一定长度的bin数据(先从Flash中读取数据，再计算CRC32)
 * 
 * @param addr  检查的起始地址
 * @param length  检查的数据长度
 * @return unsigned int  
 */
unsigned int calc_crc32(unsigned int addr, unsigned int length)
{
    unsigned int crc = 0xFFFFFFFF;

    unsigned char buffer[256];   // 分块读取（避免占用太大RAM）

    while(length > 0)
    {
        unsigned int chunk = (length > sizeof(buffer)) ? sizeof(buffer) : length;

        // 从 Flash 读取数据
        bsp_flash_read(addr, buffer, chunk);     

        // CRC 累加计算
        for(unsigned int i = 0; i < chunk; i++)
        {
            crc = (crc >> 8) ^ crc32_table[(crc ^ buffer[i]) & 0xFF];
        }

        addr += chunk;
        length -= chunk;
    }

    return crc ^ 0xFFFFFFFF;
}



/********************************************************************/


// {
//  "device": "user01"
// "fileName": "xxx.bin",
// "fileLength": 65536,
// "bSize": 512,
// "bOffset": 2,
// "crc32": 4566
// }${raw data}

/**
 * @brief  // 解析上位机下发的bin文件二进制数据  —— 解析升级的 bin文件 /sys/ota/firmware/download —— 系统的
 * 
 * @param payload   输入的JSON字符串
 * @param fn  升级的文件名
 * @param fl  升级的文件长度
 * @param bsize      升级文件的大小
 * @param offset   设备下次请求的偏移地址量
 * @param out_data  输出的数组(二进制数据)
 * @return int     
 */
int parse_ota_download(const char* payload,const char* fn,int fl,
                         unsigned int bsize,unsigned int offset,unsigned char* out_data)
{
    LogRecord(LOG_DATA,payload);

    //1、解析输入的 JSON字符串-》JISON根对象
    cJSON* root = cJSON_Parse(payload);
    if(root == NULL)    return 1; //返回错误

    //2、获取 JSON的字段
    //device
    cJSON* Device = cJSON_GetObjectItem(root,"device");
    //fileName
    cJSON* Filename = cJSON_GetObjectItem(root,"fileName");
    //fileLength
    cJSON* Filelength = cJSON_GetObjectItem(root,"fileLength");
    //bSize
    cJSON *Bsize = cJSON_GetObjectItem(root,"bSize");
    //bOffset
    cJSON* Boffset = cJSON_GetObjectItem(root,"bOffset");
    //crc32
    cJSON* Crc32 = cJSON_GetObjectItem(root,"crc32");

    if(Device == NULL || Filename == NULL || Filelength == NULL||Bsize == NULL || Boffset == NULL || Crc32 == NULL)
    {
        cJSON_Delete(root);
        return 1;
    }
    //device
    MQTTParm_t client = drv_read_mqtt();
    char* id = cJSON_GetStringValue(Device);
    if(id == NULL || strstr(id,"all") == 0 || (strstr(id,client.clientid) == 0))
    {
        cJSON_Delete(root);
        return 1;
    }
    
    //获取 数据
    char *filename = cJSON_GetStringValue(Filename);
    int filelength = cJSON_GetNumberValue(Filelength);
    int size =  cJSON_GetNumberValue(Bsize); 
    int boffset = cJSON_GetNumberValue(Boffset);
    unsigned int crc32 = cJSON_GetNumberValue(Crc32);  //改了 unsigned int //避免获取数据的拷贝错误
    if(NULL == fn || strcmp(filename, fn) != 0 || filelength != fl || bsize != size || boffset != offset)
    {
        cJSON_Delete(root);
        return 1;
    }

    //查找 JSON结束的 '}'
    char *p = strstr(payload,"}");   //获取 "}"的地址
    if(p == NULL)
    {
        cJSON_Delete(root);
        return 1;
    }
    p++;      //地址偏移一位，在"}"后面的是二进制的升级包数据(bin升级包)

    /**************CR32校验(校验bin文件)**********************/
    //CRC32 检验 二进制的固件升级信息
    unsigned int crc = get_crc32((unsigned char*)p,bsize);
    // unsigned int crc = calc_crc32((uintptr_t)p,bsize);
    if(crc != crc32 )   //若  和 读取到的 CRC32的JSON数据不同
    {
        cJSON_Delete(root);
        return 1;
    }

    //若： CRC32 校验后： 从JSON读取的数据符合 —— 输出对应的数据数组
    memcpy(out_data,p,bsize);

    //释放占用的空间
    cJSON_Delete(root);

    return 0;
}                         


// {
// "device": "user01",
// "step": "-1",
// "desc":"OTA 升级失败,请求不到升级包信息"
// }

// 设备端上报升级进度    
/**
 * @brief  设备上报 升级进度  主题：/device/ota/progress —— 8
 *  
 * @param step  上报的升级进度 (发送) 
 */
void publish_ota_progress(char step)
{
    cJSON *root = cJSON_CreateObject();
    if(root == NULL)  return;

    MQTTParm_t client = drv_read_mqtt();

    //添加 JSON的 字段
    //device
    cJSON_AddStringToObject(root,"device",client.clientid);
    //step 升级进度
    cJSON_AddNumberToObject(root,"step",step);
    // OTA升级是否成功的 信息
    cJSON_AddStringToObject(root,"desc",(step<0)?"failed":"success");
    
    /************输出JSON字符串************/
        char *str = cJSON_Print(root);
    if(str == NULL)
    {
        cJSON_Delete(root);
        return;
    }
    //发布设备的主题8
    mqtt_publish_msg(8,str);
    HAL_Delay(500);
    //记录日志信息
    LogRecord(LOG_DEBUG,str);
    //最后释放掉占用的栈空间 —— 避免栈溢出导致程序卡死
    free(str);
    cJSON_Delete(root);
}
