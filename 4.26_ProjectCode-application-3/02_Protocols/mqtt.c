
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
// 设备 “解析” 的 “回应"信号   —— “设备”发布主题4
static void publish_param_response(char * set_ack);

// 设备 “指令” 的 “回应”信号   —— “设备” 发布主题5
static void publish_comand_response(char* rep);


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
    if(str == NULL)
    {
        cJSON_Delete(root); //释放 root的动态内存
        return;
    }
    //发布MQTT的信息 ：
    mqtt_publish_msg(1,str); 
    HAL_Delay(500);     //  —— 发布数据加延时 - 避免报文的粘包    
    LogRecord(LOG_DEBUG, str);   
    free(str);  //用完后 释放 发送数据的数值 —— 避免栈溢出
    cJSON_Delete(root);   //释放掉 CJSON的根对象
}


/*************设置工作模式******************/

// {
//  "timestamp": 1723521293024,
//  "device": "451231238",
// "username": “xxxxx”,
//  "channles":16,
//  "workmode":{
//  "mode": "TimerReport",  //TimerReport 这个是设置的模式(通过FLASH的标志位判断)
//  "period":300             //动态：
//  },
//  "debug": "off",
//  "version": "1.0.0"
// }

/**
 * @brief 设置 工作的状态  //主题：/device/workstatus/update -2 
 * 
 */
void publish_workstatus(void)
{
    cJSON* root = cJSON_CreateObject();  //创建JSON的主对象
    if(root == NULL)    return;


    unsigned int timestamp = get_timestamp(); //获取时间戳
    //插入 时间戳"timestamp""
    cJSON_AddNumberToObject(root,"timestamp",timestamp); 
    
    MQTTParm_t client = drv_read_mqtt();
    //插入设备id"device""
    cJSON_AddStringToObject(root,"device",client.clientid);
    //插入设备名"username"
    cJSON_AddStringToObject(root,"username",client.username);

    unsigned int channel_count = drv_read_channel_count();
    //插入当前的通道数"channels"
    cJSON_AddNumberToObject(root,"channels",channel_count);

    //新建 子JSON对象 "workmode"
    cJSON* workmode = cJSON_CreateObject(); //工作模式
    if(NULL == workmode)
    {
        cJSON_Delete(root);
        return;
    }

    /*************通过Flash中的工作模式相关work结构体成员赋值(工作模式，周期)*****************/
    WorkMode_t work = drv_read_workmode(); //获取工作模式信息
    //插入 “mode”
    cJSON_AddStringToObject(workmode,"mode", (work.mode == 0)?"TimerReport":"SleepReport");
    //插入 “period”
    cJSON_AddNumberToObject(workmode,"period",work.period);
    /*************************************************************/
    //将 “workmode”对象 添加到 root对象
    cJSON_AddItemToObject(root,"workmode", workmode);
    unsigned int isdebug = drv_read_debug();
    //插入 “debug”
    cJSON_AddStringToObject(root,"debug",(isdebug == 0)?"off":"on");

    char version[64]= {0};  //存储版本信息的数组
    drv_read_version(version);  //获取版本信息 —— 保存到数组中
    //插入 “version”
    cJSON_AddStringToObject(root,"version",version);

    char *str = cJSON_Print(root); //输出 JSON格式
    if(root == NULL)
    {
        cJSON_Delete(root);
        return;
    }

    //发布mqtt的信息
    mqtt_publish_msg(2,str);  

    HAL_Delay(500);   //  —— 发布数据加延时 - 避免报文的粘包    
    LogRecord(LOG_DEBUG,str);

    free(str); //释放 json发布报文数组的动态内存
    cJSON_Delete(root);   //释放掉 CJSON的根对象
}



// {
// "timestamp": "1723521293024",
// "device": "user01",
// "username": "xxxxx",
// "power": 12010,
// "signal":-33,
// "data”:[
// {"channel":1, "type":2, "value":1024}, //根据开启的通道数
// ……
// ]
// }

/**
 * @brief MQTT发布的 JSON格式“数据”信息 //主题：/device/data/update     -3
 * 
 */
void publish_data(void)
{
    cJSON* root = cJSON_CreateObject(); //CJSON的根对象
    if(root == NULL)  return;

    //1、获取时间戳
    unsigned int timestamp = get_timestamp(); //获取时间戳(外部RTC的寄存器)
    //添加时间戳
    cJSON_AddNumberToObject(root,"timestamp",timestamp);
    //2、获取设备的信息
    MQTTParm_t client = drv_read_mqtt();
    //添加设备的信息 ： ID，用户名
    cJSON_AddStringToObject(root,"device",client.clientid);
    cJSON_AddStringToObject(root,"username",client.username);
    
    //3、获取 电池的电量
    float power_value = power_input_get();
    //将电池的电压放大 1000倍 —— 手册上写的，为了转换成整数
    unsigned int power = power_value * 1000;
    //插入 power
    cJSON_AddNumberToObject(root,"power",power);

    //4、4G模块的信号强度
    float signal_power = get_signal_power(); //获取4G模块的信号强度
    cJSON_AddNumberToObject(root,"signal",signal_power);

    //5、数据的数组部分 —— 数组
    cJSON *data = cJSON_CreateArray();  //创建 CJSON的数组

    //获取当前的通道数量
    unsigned int channel_count = drv_read_channel_count();
    if(channel_count > MAX_CHANNEL_COUNT)
    {
        channel_count = MAX_CHANNEL_COUNT;  //最多只有16个通道
    }

    //获取通道的类型
    unsigned char types[MAX_CHANNEL_COUNT] = {0};  //存储16个通道的 通道类型  

    drv_read_channel_type((char*)types);  //获取通道的"类型"

    //循环写多个通道
    for(unsigned int i=0;i<channel_count;i++)
    {
        if(types[i] == 0 || types[i] == 0xFF) //没有设置过  //0xFF —— 未设置过的Flash
           continue;  //直接继续下面的循环 (没有通道标识的)
        
        //channel 从1开始计数
        unsigned short freq = vm501_read_frq(i + 1); //频率
        unsigned short res = vm501_read_res(i + 1);  //电阻值
        unsigned short temp = vm501_read_temp(i + 1); //温度

        cJSON* channel = cJSON_CreateObject(); //创建对象
        if(channel == NULL)
        {
            cJSON_Delete(root);
            cJSON_Delete(data);
            return;
        }

        //插入channnel 通道数
        cJSON_AddNumberToObject(channel,"channel",i+1);
        //插入 type 通道的类型
        cJSON_AddNumberToObject(channel,"type", types[i]);
        //擦入测的数值
        char string[128]= {0}; //数据的数组
        //格式化 字符串的格式
        sprintf(string,"F=%d,R=%d,T=%d",freq,res,temp);
        cJSON_AddStringToObject(channel,"value",string);

        //将channel 插入 到 data对象(数组)里面
        cJSON_AddItemToArray(data,channel);
    }
    //将 data 添加到 root的根对象
    cJSON_AddItemToObject(root,"data",data);

    //整体的 消息 json 格式存储到数组中
    char *str = cJSON_Print(root);
    if(str == NULL)
    {
        cJSON_Delete(root);
        return;
    }
    //mqtt发布的 JSON格式消息
    mqtt_publish_msg(3,str);
    HAL_Delay(500);   //  —— 发布数据加延时 - 避免报文的粘包    
    //存储数据data的 日志信息
    LogRecord(LOG_DEBUG, str);
    
    //用完后 —— 释放掉用的栈空间
    free(str);  //清空数组占用的栈空间
    cJSON_Delete(root);
}


// {
// "device": "user01",
// "desc": "success"
// }

/**
 * @brief  //cmd 配置指令的回应  //主题：/device/param/response    - 4（设备解析的响应 ）
 * 
 * @param set_ack   响应的类型参数： success：成功 ，failed：失败
 */
static void publish_param_response(char * set_ack)
{
    
    //1、创建 CJSON的树对象
    cJSON * root = cJSON_CreateObject();
    if(root == NULL)        return;
    
    /****2、JSON树对象插入 字符串字段到 JSON树对象****/

    //获取 MQTT的初始化数据 —— 设备的ID
    MQTTParm_t client = drv_read_mqtt();
    //2.1 添加 字符串字段 到 JSON对象
    cJSON_AddStringToObject(root,"device", client.clientid); 

    //2.2 添加 响应的字段 到 JSON对象
    cJSON_AddStringToObject(root,"desc", set_ack);
    /****************************************/
    char *str = cJSON_Print(root); //输出 JSON格式
    if(str == NULL)
    {
        cJSON_Delete(root);
        return;
    }

    //发布mqtt的信息
    mqtt_publish_msg(4,str);  
    HAL_Delay(500);
    LogRecord(LOG_DEBUG,str);

    free(str); //释放 json发布报文数组的动态内存
    cJSON_Delete(root);   //释放掉 CJSON的根对象
}




// {
// "device": "all",
// "username": "xxxxx",
// "params": [
//  {"channel":1, "type":”xxx”},
//  {"channel":2, "addr":”xxx”},
//  ……
// ]
// }

/**
 * @brief  // 解析"上位机"发来的参数配置报文   —— 解析 JSON的报文信息 //主题：/sys/param/update   
 //  //系统的解析“配置的报文” —— MQTT服务器系统
 * 
 * @param payload  传入的配置报文JSON字符串 (JSON字符串) - 设备订阅话题接收的JOSN报文
 */
void parse_param_update(const char* payload)
{
    LogRecord(LOG_DATA, payload); //保存日志信息到 SD卡/文件操作系统

    //1、解析 JSON字符串 -》 JSON对象
    cJSON *root = cJSON_Parse(payload);  //解析数据(JSON字符串转 —— 数据)
    if(root == NULL)    return;

    /********************2、获取JSON的字段*****************************/
    cJSON *device = cJSON_GetObjectItem(root,"device");  //"device"字段
    //cJSON *username = cJSON_GetObjectItem(root,"username"); //"username"字段

    cJSON *params = cJSON_GetObjectItem(root,"params"); //"params"字段(JOSN字符段)
    if(device == NULL || params == NULL) //查找的字段为空
    {
        cJSON_Delete(root);  //释放掉 JSON对象的栈空间
        return;
    }
    /******************************************************************/
    //获取MQTT参数
    MQTTParm_t client = drv_read_mqtt();  //获取MQTT的结构体参数

    //获取 “device”字段的 “字符串”值
    char *id = cJSON_GetStringValue(device); //JSON -》 JSON字符串
    //获取 “username”字段的 “字符串”值
    //char *usname = cJSON_GetStringValue(username);
    //id,usname 不能为空，  id的字符串值要为"all" 也要和读取的mqtt参数一致
    if((id == NULL)||(strstr(id,"all") == 0 && strstr(id,client.clientid) == 0))
    {
        cJSON_Delete(root);
        return;
    } 

    /*************params 数组的处理：************/
    //获取 parms 数组的 索引大小 //有多少个
    int size = cJSON_GetArraySize(params); //有几个通道

    //获取前先 清除以前的通道配置 数组
    char types[MAX_CHANNEL_COUNT] = {0};  //通道类型的配置数组 - 清0
    //读取写入Flash中配置(最后一页)
    drv_read_channel_type((char*)types); //获取已有的 通道数

    //改变某些通道的配置值
    for(int i=0;i<size;i++)
    {
        // 获取 数组索引为 i 的字符串
        cJSON *data = cJSON_GetArrayItem(params,i); //获取"params"的JOSN段

        //获取  JSON的字段“channel”和“type”  (获取数组中的  “目标字段”)
        cJSON *channel = cJSON_GetObjectItem(data,"channel");
        cJSON *type = cJSON_GetObjectItem(data,"type");

        if(data == NULL||channel == NULL|| type == NULL)
        {
            cJSON_Delete(root);
            return;
        }
            
        //获取 通道号 和 通道类型 (数值)
        int ch = cJSON_GetNumberValue(channel);
        int ty = cJSON_GetNumberValue(type);

        char str[64] = {0};
        sprintf(str,"Change type[%d] from %d to %d\r\n",ch,types[ch-1],ty);
        LogRecord(LOG_DEBUG,payload); //记录日志

        types[ch - 1] = ty; //通道类型
    }
    drv_save_channel_type(types); //保存通道类型的设置
    //用完后释放栈空间
    cJSON_Delete(root);

    //最后发布cmd成功的信息
    publish_param_response("success");
}



// {
// "device": "user01",
// "desc": "success"
// }
/**
 * @brief   "设备"发布 的指令响应  —— 主题：/device/command/response —— 5
 * 
 * @param rep   响应的类型参数： success：成功 ，failed：失败
 */
static void publish_comand_response(char* rep)
{
    cJSON* root = cJSON_CreateObject();
    if(NULL == root)    return;
    // 获取MQTT参数
    MQTTParm_t client = drv_read_mqtt();
    // 添加device字段
    cJSON_AddStringToObject(root, "device", client.clientid);
    // 添加desc字段
    cJSON_AddStringToObject(root, "desc", rep);
    
    char* str = cJSON_Print(root);
    if(NULL == str)
    {
        cJSON_Delete(root);
        return;
    }
    mqtt_publish_msg(5, str);
    HAL_Delay(500);
    LogRecord(LOG_DEBUG, str);  // 日志记录
    free(str);
    cJSON_Delete(root);
}









// {
// "device": "all",
// "command": "reboot","SetRTC", "OTA", "Debug", 
// "Log", "SetWorkMode", "GetWorkStatus", "GetData"
// "time": "2024.8.21,10:15:30"
// "status”: "enable" "disable"
// "mode”: "TimerReport" “SleepReport",
// "period": 500
// }

/**
 * @brief   // 解析上位机(服务器)发来的指令 —— 解析控制指令 //主题：/sys/command/set    —— 系统解析上位机的控制指令 —— MQTT系统服务器解析cmd控制指令
 * 
 * @param payload     要解析的 “JSON字符串"
 */
void parse_command_payload(const char* payload)
{
    LogRecord(LOG_DATA, payload); //保存日志信息到 SD卡/文件操作系统(打印数据)

    cJSON *root = cJSON_Parse(payload);  //解析JSON中的数据(解析JOSN的字符串)
    if(root == NULL)    return;

    //获取“device” “设备ID” 字段
    cJSON * device = cJSON_GetObjectItem(root,"device");
    //获取“command” “指令”字段 —— 这个字段要分类处理
    cJSON *command = cJSON_GetObjectItem(root,"command");
    if(device == NULL || command == NULL)
    {
        cJSON_Delete(root);
        return;
    }

    //获取MQTT的参数
    MQTTParm_t client = drv_read_mqtt();
    //获取 “device”字符串的 值
    char* id = cJSON_GetStringValue(device);

    //id 不能为空，  id的字符串值要为"all" 也要和读取的mqtt参数一致
    if((id == NULL)||(strstr(id,"all") == 0 && strstr(id,client.clientid) == 0))
    {
        cJSON_Delete(root);
        return;
    } 

    /***********"command* 字段的处理*****************/
    char* cmd = cJSON_GetStringValue(command);  //获取 "command" 字符串值
    if(cmd == NULL)
    {
        cJSON_Delete(root);
        return;
    }

    //1、查找 “reboot” —— 重新“复位” 
    if(strcmp(cmd,"reboot") == 0 || strcmp(cmd,"reload") == 0)   //字符串相同
    {
        cJSON_Delete(root);
        publish_comand_response("success");  //指令发布成功回应
		//发布设备“下线”
		publish_connect_action("offline");   //发布"下线""
        //执行软件复位
        software_reset();  //软件复位 
    }
    //2、查找“SetRTC” —— 设置/更新RTC的时间
    else if(strcmp(cmd,"SetRTC") == 0)
    {
        cJSON *time = cJSON_GetObjectItem(root,"time");  //查找 “time”字段
        char* str = cJSON_GetStringValue(time);  //获取对应的 “字符串”
        if(time == NULL || str == NULL)
        {
            cJSON_Delete(root);
            return;
        } 
        //更新 RTC的时间   格式：“2024.8.21,10:15:30”
        rx8111ce_set_time(get_time_from_string(str));
        //发布指令设置 成功
        publish_comand_response("success");
    }
    //3、查找 “OTA” —— OTA的远程升级
    else if(strcmp(cmd,"OTA") == 0)
    {
        drv_save_update();  //保存对OTA升级标志位的设置
        publish_comand_response("success");
        software_reset();    //软件复位 -  跳转程序 先进入 bootloader(引导程序)
    }
    //4、查找 “Debug” 
    else if(strcmp(cmd,"Debug") == 0)
    {
        //获取JSON对象的 节点/字段
        cJSON *status = cJSON_GetObjectItem(root,"status");
        // JSON转  “字符串"
        char *str = cJSON_GetStringValue(status);
        if(status == NULL || str == NULL)
        {
            cJSON_Delete(root);
            return;
        }
        //"enable"  —— 可以设置触发一次 RTC —— 唤醒低功耗
        if(strcmp(str,"enable") == 0)
        {
        }
        //"disable"   —— 进入低功耗
        else if(strcmp(str,"disable") == 0)
        {
        }

        //发布 cmd指令 成功
        publish_comand_response("success");
    }
    //5、查找 “Log”
    else if(strcmp(cmd,"Log") == 0)
    {
        cJSON *status = cJSON_GetObjectItem(root,"status");

        char *str = cJSON_GetStringValue(status);
        if(status == NULL || str == NULL)
        {
            cJSON_Delete(root);
            return;
        }
        //查找字符串内容
        if(strcmp(str,"enable") == 0)
        {
            
        }
        else if(strcmp(str,"disable") == 0)
        {
        }
        //发布成功
        publish_comand_response("success");
    }
    //6、查找 “SetWorkMode”
    else  if(strcmp(cmd,"SetWorkMode") == 0)
    {
        // 获取 JSON 的字段
        cJSON* mode = cJSON_GetObjectItem(root,"mode");   //模式： 0：定时模式 ，1：睡眠模式
        cJSON* period = cJSON_GetObjectItem(root,"period"); //周期
        //获取 字段内的 数值
        char* mode_str = cJSON_GetStringValue(mode);
        int period_value = cJSON_GetNumberValue(period);
        //对象为空 ， 模式设置 字符串为空 
        if(mode == NULL || period == NULL || mode_str == NULL )
        {
            cJSON_Delete(root);
            return;
        }
        /*************设置工作模式**************/
        WorkMode_t workmode = drv_read_workmode();
        if(strcmp(mode_str,"TimerReport") == 0) //定时模式
        {
            workmode.mode =  0; //模式的标志位 改为 —— 定时模式(flash中的)
        }
        else if(strcmp(mode_str,"SleepReport")  == 0 )//睡眠模式
        {
            workmode.mode = 1;  //标注位改为 睡眠模式 (flash中的)
        }
        //设置 工作的周期
        workmode.period = period_value; //订阅JOSN报文中的 设置周期
        //保存设置
        drv_save_workmode(workmode);   //保存对定时模式的设置到 Flash中
        //直接软件复位 —— 到新的模式
        software_reset();  
        // //发布成功JSON消息
        // publish_comand_response("success");
        // //上报工作状态
        // publish_workstatus();
        // //上报数据
        // publish_data();   
    }
    //7、查找 “GetWorkStatus”
    else if(strcmp(cmd,"GetWorkStatus") == 0)
    {
        publish_comand_response("success");
        publish_workstatus();
    }
    //8、查找 “GetData”
    else if(strcmp(cmd,"GetData") == 0)
    {
        publish_comand_response("success");
        publish_data();
    }
    //最后使用完成后 —— 释放掉 root对象占的栈空间
    cJSON_Delete(root);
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
//crc32 —— 数据校验算法，用于检测 数据在传输中是否 发生错误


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

// 计算CRC32的值  —— 获取 crc32的数值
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
 * @brief  crc32 校验 一定长度的bin数据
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
    if(id == NULL ||(strstr(id,"all") == 0 && (strstr(id,client.clientid) == 0)))
    {
        cJSON_Delete(root);
        return 1;
    }
    
    //获取 数据
    char *filename = cJSON_GetStringValue(Filename);
    int filelength = cJSON_GetNumberValue(Filelength);
    int size =  cJSON_GetNumberValue(Bsize); 
    int boffset = cJSON_GetNumberValue(Boffset);
    int crc32 = cJSON_GetNumberValue(Crc32);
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
    p++;      //地址偏移一位，在"}"后面的是二进制的升级包数据

    /**************CR32校验**********************/
    //CRC32 检验 二进制的固件升级信息
    int crc = get_crc32((unsigned char*)p,bsize);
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
