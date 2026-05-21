//4、Modules
#include "drv_net.h"
#include "drv_config.h"

//5、BSP
#include "bsp_gpio.h"
#include "bsp_uart.h"
//HAL
#include "main.h"
#include "stm32f1xx_hal.h"

//C
#include <string.h>
#include <stdio.h>

#define USE_NET_LOG   (0) //是否开启log打印  //关闭log打印
//百度“printf”的宏定义
#if  USE_NET_LOG
#define Netlog(fmt, ...)        printf(fmt, ## __VA_ARGS__)
#else
#define Netlog(fmt, ...)
#endif //  USE_NET_LOG


/************MQTT的名字和密码*******************/
#define USERNAME        "collector-board"
#define PASSWORD        "123456789"

/********************************************/

/****************内部函数的声明********************/
//进入"AT指令模式"
static int enter_command_mode(void);
//退出"AT指令模式" —— 进入“网络透传模式”
static int exit_command_mode(void);
//保存配置并复位
static int save_config_and_reset(void);
//设置是否开启“消息回显”
static int set_reshow_enable(const char* string);
//设置4G模块的工作模式 
static int set_workmode(const char* string);
//设置打包数据长度
static int set_uart_packet_len(unsigned short len);
//设置 打包间隔时间
static int set_uart_packet_time(unsigned short time);
//是否 使能心跳包
static int set_heart_enable(const char* string);

/********************设置MQTT的部分**********************/
//设置 MQTT的心跳包
static int set_mqt_heart(unsigned short keepalive,unsigned char cleansession);
//设置 MQTT“发布的主题”
static int set_mqtt_publish_topic(unsigned char pubnum,unsigned char puben,const char* topic,
                                  unsigned char qos,unsigned char retained);
//设置 MQTT“订阅的主题”                                  
static int set_mqtt_subscribe_topic(unsigned char pubnum,unsigned char puben,
                                    const char* topic,unsigned char qos);

//设置 MQTT的工作模式                                    
static int set_mqtt_mode(unsigned char mode);
//设置 MQTT的版本
static int set_mqtt_version(unsigned char version);
//设置 MQTT服务器的地址ip
 static int set_mqtt_server_ip(const char* ip, unsigned short port);
 //获取 MQTT客户端的ID
 static long long  get_mqtt_clientid(void);
 //设置 MQTT的客户端ID
static int set_mqtt_clientid(const char* clientid);
//设置 MQTT的 用户名
static int set_mqtt_username(const char* username);
//设置 MQTT的 用户密码
static int set_mqtt_password(const char* password);

/*****************变量的声明*******************************/
static commandmode_state_t command_mode = MODE_NET;  //默认为 “网络透传模式”
/************************************************/

//初始化： 复位，恢复出厂化和串口2
int drv_net_init()
{
    /*****1、初始化 复位和恢复出厂化 引脚，和串口2 引脚****/
    net_reset_reload_gpio_init();
    int ret = bsp_usart2_init();   
    if(ret < 0) return ret;    
    //软件复位net的引脚
    net_reset();    //   —— 引脚的硬件复位 

    /****************AT指令设置的部分***********************/
    long long id = get_imei();   //获取 IMEI码：内部会调用退出“AT指令模式”：动态获取id
    char idstr[16] = {0};   //ID信息数组
    sprintf(idstr,"%lld",id);   //给数组赋值当前 获取的 动态MQTT的id号

    while(enter_command_mode() != 0);  //进入“AT指令模式” —— 不成功一直尝试   （进入“指令”模式）
    /******************AT指令模式设置****************************/
    //判断4G模块曾经是否被配置过，若配置过将不再初始化配置-直接读flash中的设备配置信息
    //没有被配置过的 4G模组的MQTT客户端ID”不等于“模块自身的 IMEI码 
    //判断当前的4G模块是否有被更改过(比如：换插的模块了，但是32Flash确实有配置信息)
    //1、32中的Flash无配置信息 或 4g模块不匹配(插拔替换了)  —— 执行初始化
    if(drv_read_net_config() != 0x99 || get_mqtt_clientid() != id)      //确保当前为“4G模式” 对应的MQTT的id号也正确(判断4G模块是否被更换过)
    {
        // set_reshow_enable("OFF");   //关闭消息回显
        set_workmode("MQTT");       //MQTT工作模式(MQTT通信模式)
        set_uart_packet_len(4096);  //报文长度
        set_uart_packet_time(500);  //报文的间隔时间
        set_heart_enable("OFF");   //关闭心跳包，心跳包 —— 定时发一个数据，证明mqtt还在通信

        /**设置"发布的主题"   —— “下位机”单片机 发布的 —— 只有下位机的 发布要输出 JSON字符串**/
        set_mqtt_publish_topic(1, 1, "/device/client_connect_action", 0, 0);  //上/下线
        set_mqtt_publish_topic(2, 1, "/device/workstatus/update", 0, 0);  //工作状态
        set_mqtt_publish_topic(3, 1, "/device/data/update", 0, 0);         //数据上报
        set_mqtt_publish_topic(4, 1, "/device/param/response", 0, 0);      //cmd控制 配置指令的响应
        set_mqtt_publish_topic(5, 1, "/device/command/response", 0, 0);        //设备请求 上位机发送 OTA升级数据
        set_mqtt_publish_topic(6, 1, "/device/ota/firmware/request", 0, 0);    //OTA升级请求
        set_mqtt_publish_topic(7, 1, "/device/ota/firmware/download/request", 0, 0); //OTA请求下载bin包   
        set_mqtt_publish_topic(8, 1, "/device/ota/progress", 0, 0);            //OTA的更新进度
        /*****设置"订阅的主题"*******/
        set_mqtt_subscribe_topic(1, 1, "/device/param/update", 0);   //订阅上报的数据
        set_mqtt_subscribe_topic(2, 1, "/device/command/get", 0);//获取控制指令 //设备订阅的话题"/device/command/get" - 因此物联网平台发的控制指令都是2开头的(订阅号)
        set_mqtt_subscribe_topic(3, 1, "/device/ota/upgrade", 0);     //收OTA信息
        set_mqtt_subscribe_topic(4, 1, "/device/ota/firmware/get", 0);   //获取客户端发送的数据

        /**设置MQTT的工作模式，MQTT的通信版本，MQTT服务器的地址和端口号****/ 
        set_mqtt_mode(1);   //设置为 MQTT的“分发模式”
        set_mqtt_version(3);  //设置MQTT的版本//3.1
        set_mqtt_server_ip("8.137.32.73",1883);  //(连接)公共的服务器 - 服务器改了！！！
        /***********设置MQTT客户端的信息***********/
        set_mqtt_clientid(idstr);       //客户端的ID  —— mqtt服务器实时分配的
        set_mqtt_username(USERNAME);     //客户端的名称
        set_mqtt_password(PASSWORD);    //客户端的密码
        /*************************************/
        //保存配置并重启  —— 保存对4G模块的配置信息并重启
        save_config_and_reset();
        //将更改的信息写入Flash中(最后一页) —— 写入Flash
        drv_save_net_config();   //初始化信息写入 Flas中，初始化4G模块后 - 将设备结构体的is_NetConfiged成员赋值为0x99

        //MQTT的服务器
        MQTTParm_t client;   //MQTT服务器
        /******字符串复制 —— 设置成员的数值(给结构体的成员赋值)****/
        strcpy(client.clientid,idstr);  //ID
        strcpy(client.username,USERNAME); //用户名
        strcpy(client.password,PASSWORD); //密码
        /*************************************/
        drv_save_mqtt(client);   //保存设置的 MQTT信息 ，将对MQTT的配置信息写入Flash中
    }
    //2、Flash中已有配置信息，4G模块ID匹配 —— 直接退出"AT指令模式"
    else   
    {
        while(exit_command_mode() != 0);  //网络透传模式
    }
    return 0;
}






/**********************内部静态函数********************************/

/**
 * @brief   进入“AT指令模式”
 * 
 * @return int  //返回：是否成功
 */
 //1. 发送“+++”，
 //2.接收到‘a’的3秒内 发送 ‘a’，接收到‘+OK’ -> 进入"AT指令模式""
static int enter_command_mode(void)
{
    char buf[] = "+++";
    //发送前先清除缓冲区的数据
    bsp_usart2_clear();
    //1、通过串口发送“+++”
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0)  return -1;
    //等待接收信号‘a’
    HAL_Delay(1000);
    Netlog("%s",buf);
    char ack = 0;  //接收响应信号字符
    ret = bsp_usart2_read((unsigned char*)&ack,1); //读取1字节的应答信号
    if(ret < 0 ) return -1;
    Netlog("%c",ack);
    //判断接收到的第一个应答字符
    if(ack == 'a')   //收到了正确的响应字符
    {
        //3秒内发送‘a’
        ret = bsp_usart2_write((unsigned char*)&ack,1);
        if(ret < 0) return -1;
        HAL_Delay(1000);
        //清空数组 buf内的数据 —— 用来接收最后的应答信号
        memset(buf,0,strlen(buf));  //清空数组内的数据
        //读取最后的应答信号
        ret = bsp_usart2_read((unsigned char*)buf,3); //读取3字节的应答信号
        if(ret < 0) return -1;
        Netlog("%s",buf);
        //验证最后的应答信号是否是 "+OK"
        if(strcmp(buf,"+ok") == 0)  //是正确的应答信号
        {
            //模式标志位变为 “AT指令模式”
            command_mode = MODE_AT;
            return 0;
        }
    }
    //开始就未接收到‘a’
    return -1;
}

/**
 * @brief 退出“AT指令模式”
 * 
 * @return int   //返回：是否成功
 */
 //1. 发送“AT+ENTM\r\n”
 //2. 接收到 "\r\nOK\r\n"  ->  退出“AT指令模式”,回到“网络透传模式”
static int exit_command_mode(void)
{
    char buf[16] = "AT+ENTM\r\n";
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(500);    //等待模组响应
    Netlog("%s",buf);
    memset(buf,0, strlen(buf));
    //接收应答信号
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号是否为 “\r\nOK\r\n”
    //strcmp 字符串对比函数 —— 相同返回值为0
    if(strstr(buf,"\r\nOK\r\n") != 0) //接收到正确的应答信号
    {
        //模式标志位 改成“网络透传模式”
        command_mode = MODE_NET;
        return 0;
    }        
    //没接收到正确的应答
    return -1;
}


/**
 * @brief 保存配置并复位 - 默认网络透传模式
 * 
 * @return int  //返回：是否成功
 */
//1.发送“AT+S\r\n”
//2. 接收到 "\r\nOK\r\n" 
static int save_config_and_reset(void)
{
    char buf[16] = "AT+S\r\n";
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(2000);  //等待复位
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    //接收应答
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)
    {
        command_mode = MODE_NET;  //网络透传模式
        return 0;
    }
    //错误的应答信号
    return -1;
}

/**
 * @brief Set the reshow enable object 设置回显模式
 * 
 * @param string  ON/OFF  //（开启/关闭）回显模式
 * @return int  
 */
 //1.发送“AT+E=string\r\n”
 //2. 接收到 "\r\nOK\r\n"
static int set_reshow_enable(const char* string)
{
    //参数只能是 “ON”或“OFF”
    if(strcmp(string,"ON") !=0 && strcmp(string,"OFF") != 0) //ON 或 OFF 都不是
        return -1;
    char buf[16] = {0};
    sprintf(buf,"AT+E=%s\r\n",string); //sprintf给字符串赋值
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
	Netlog("%s", buf);
    //验证
    if(strstr(buf,"\r\nOK\r\n") != 0)
    {
        return 0;
    }
    return -1;
}

/**
 * @brief Set the worlmode object 设置vm501的工作模式
 * 
 * @param string  设置模式的字符串：CMD(AT指令模式)/NET(网络透传模式)/HTTPD/MQTT/MQTT(MQTT的模式),NOR/MQTT,ALI
 * @return int 
 */
 //1.发送“AT+WKMOD=string\r\n”
 //2. 接收到 "\r\nOK\r\n"
static int set_workmode(const char* string)
{
    if(strcmp(string,"CMD") != 0 && strcmp(string,"NET") != 0 && strcmp(string,"HTTPD") != 0 
    && strcmp(string,"MQTT") != 0 && strcmp(string,"MQTT,NOR") != 0 && strcmp(string,"MQTT,ALI") != 0 )
        return -1;
    char buf[16] = {0}; //这个不给位 ，sprintf会有警告
    sprintf(buf,"AT+WKMOD=%s\r\n",string);
    int ret = bsp_usart2_write((unsigned char*)buf, strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    if(strstr(buf,"\r\nOK\r\n") != 0)
    {
        return 0;
    }
    return -1;
}



/**
 * @brief Get the signal power object 查询“信号强度”  —— 外部要调用的
 * 
 * @return float  返回：signal：信号强度
 */
 //1. 发送 “AT+signal\r\n”
//2. 接收到“\r\n+signal: xx,xx\r” 和“\r\n\rOK\r\n”
float get_signal_power(void)
{
    //1、确保为 “AT指令模式” 
    if(command_mode == MODE_NET)
    {
        //切换成 AT指令模式
        while(enter_command_mode() != 0); //进入"AT指令模式" ，失败一直尝试
    }
    //发送AT指令
    char buf[32] = "AT+signal\r\n";
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) 
    {
        //错误时：退出AT指令模式
        while(exit_command_mode() != 0); //退出"AT指令模式" ，失败一直尝试
        return -1;
    }

    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf ,0, strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    
    //退出“AT指令模式” —— 进入“网络透传模式”
    while(exit_command_mode() != 0);  //读完数据后 —— 退出“AT指令模式”
    if(ret < 0)
    {
        return -1;
    }
    Netlog("%s",buf);
    //验证接收到的响应信号
    //查找字符串
    if(strstr(buf, "\r\nOK\r\n") == NULL)  // 没有收到了正确的指令响应
    {
        return -1;
    }
    char *p = strstr(buf,"+signal: ");  //查找字符串 “+signal： ”
    if(p == NULL) //未查找到响应
    {
        return -1; 
    }
    p = p + strlen("+signal: "); //地址偏移:指针的地址偏移
    unsigned char rssi  = 0;  //信号质量
    //组合数值，直到下一个‘，’
    while(*p != ',')
    {
        //“字符串” 转换成 “数字”
        rssi = rssi * 10 + *p - '0';
        p++; //指针的地址偏移  —— 一定要加上这个
    }
    //通过signal的计算公式返回值： signal = (rssi + 113) / 2
    return (rssi + 113) / 2.0;
}






/**
 * @brief Get the imei object   // 获取IMEI(IMEI码) （64位）
 * 
 * @return long long   返回：IMEI码
 */
 //1、发送“AT+IMEI\r\n”
//2.接收到 “\r\n+IMEI:xx\r\n” 和“\r\nOK\r\n”
long long get_imei(void)
{
    //1、确保为 “AT指令模式” 
    if(command_mode == MODE_NET)
    {
        //切换成 AT指令模式
        while(enter_command_mode() != 0); //进入"AT指令模式" ，失败一直尝试
    }
    //发送AT指令
    char buf[64] = "AT+IMEI\r\n";
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) 
    {
        //错误时：退出AT指令模式
        while(exit_command_mode() != 0); //退出"AT指令模式" ，失败一直尝试
        return -1;
    }

    HAL_Delay(500);
    Netlog("%s",buf);
    memset(buf ,0, strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    
    //退出“AT指令模式” —— 进入“网络透传模式”
    while(exit_command_mode() != 0);  //退出指令模式
    if(ret < 0)
    {
        return -1;
    }
    Netlog("%s",buf);
    
    //验证接收到的响应信号
    //查找字符串
    if(strstr(buf, "\r\nOK\r\n") == NULL)  // 没有收到了正确的指令响应
    {
        return -1;
    }
    char *p = strstr(buf,"+IMEI:");  //查找字符串 “+IMEI： ”
    if(p == NULL) //未查找到响应
    {
        return -1; 
    }
    p = p + strlen("+IMEI:"); //地址偏移
    long long imei  = 0;  //信号质量
    //组合数值，直到下一个‘，’
    while(*p != '\r')
    {
        //“字符串” 转换成 “数字”
        imei = imei * 10 + *p - '0';
        p++;
    }
    //返回IMEI码(数字)
    return imei;
}


/**
 * @brief Set the uart packet len object //设置 串口数据的“打包长度”
 * 
 * @param len   设置的“打包长度” // len:5~4096
 * @return int   返回：是否成功
 */
 //1. 发送 "AT+UARTFL=len\r\n"
//2. 接收到 “\r\nOK\r\n”
static int set_uart_packet_len(unsigned short len)
{
    if(len < 5 || len > 4096)
        return -1;
    //发送指令
    char buf[32] = {0};
    sprintf(buf,"AT+UARTFL=%d\r\n",len);
    int ret =bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0) //字符串匹配
    {
        return 0;
    }

    return -1;
}


/**
 * @brief Set the uart packet time object  //设置 串口数据的“打包时间”
 * 
 * @param time  设置的串口打包时间 // time:20~500ms
 * @return int   返回：是否成功
 */
 //1. 发送“AT+UARTFT=time\r\n”
//2.接收“\r\nOK\r\n”
static int set_uart_packet_time(unsigned short time)
{
    //time : 20~500ms
    if(time < 20 || time > 500)
        return -1;
    char buf[32] = {0};
    sprintf(buf,"AT+UARTFT=%d\r\n",time);
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));

    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)
    {
        return 0;
    }
    return -1;
}

/**
 * @brief Set the heart enable object 设置是否使能心跳包
 * 
 * @param string   "ON"/OFF //开启/关闭
 * @return int   返回：是否成功
 */
 //1. 发送"AT+HEARTEN=xx\r\n"
//2. 接收到“\r\nOK\r\n”
static int set_heart_enable(const char* string)
{
    if(strcmp(string, "ON")!=0 && strcmp(string, "OFF")!=0)  //strcmp == 0 表示相同
        return -1;      
    char buf[32] = {0};
    sprintf(buf, "AT+HEARTEN=%s\r\n", string);
    int ret = bsp_usart2_write((unsigned char*)buf, strlen(buf));
    if(ret < 0) return -1;
    
    HAL_Delay(100);      // 等待模块的响应
    Netlog("%s",buf);
    memset(buf, 0, strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    if(strstr(buf, "\r\nOK\r\n") != 0)  // 收到了正确的指令响应，
    {
        return 0;
    }
    return -1;
}

/**************************设置MQTT的部分***************************************/
/**
 * @brief Set the mqt heart object  设置 MQTT的心跳包 和是否清除缓存
 * 
 * @param keepalive 心跳包间隔 keepalive: 0~65535
 * @param cleansession   是否清除缓存 0(关闭清除缓存)/1(开启清除缓存)
 * @return int  返回：是否成功
 */
 //1. 发送"AT+MQTTCFG=keepalive,cleansession\r\n"
//2. 接收到“\r\nOK\r\n”

static int set_mqt_heart(unsigned short keepalive,unsigned char cleansession)
{
    if( keepalive == 0 ||keepalive > 65535)
        return -1;
    if(cleansession != 0 && cleansession != 1)
        return -1;

    char buf[64] = {0};
    sprintf(buf,"AT+MQTTCFG=%d,%d\r\n",keepalive,cleansession);
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return -1;

    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)
    {
        return 0;
    }
    return -1;
}

/**
 * @brief Set the mqtt publish topic object // 设置MQTT发布topic
 * 
 * @param pubnum  主题编号 1~10
 * @param puben     发布是否使能： 1：使能 ， 0：未使能   //一般是 1
 * @param topic    发布的“主题”
 * @param qos      消息的等级  0~2  //一般是 0
 * @param retained   重连是否接收新数据  0：不接收新数据 ， 1：接收新数据 // 一般是 0
 * @return int    返回：是否成功
 */
 //1. 发送：AT+MQTTPUBTP=pubnum,puben,topic,qos,retained\r\n
 //2. 接收到“\r\nOK\r\n”

static int set_mqtt_publish_topic(unsigned char pubnum,unsigned char puben,const char* topic,
                                  unsigned char qos,unsigned char retained)
{
    //限制填入的参数
    if(pubnum == 0  || pubnum > 10)   return -1;
    if(puben != 0 && puben != 1)    return -1;
    if(topic == NULL)   return -1;
    if( qos > 2)  return -1;
    if(retained != 0 && retained != 1)  return -1;

    //发送AT指令
    char buf[256] = {0};
    sprintf(buf,"AT+MQTTPUBTP=%d,%d,%s,%d,%d\r\n",pubnum,puben,topic,qos,retained);
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0 )    return -1;
    //清除buf消息-准备接收响应信号
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)  //收到正确的应答信号
    {
        return 0;
    }
    return -1;
}


/**
 * @brief Set the mqtt subscribe topic object  设置订阅topic
 * 
 * @param pubnum  主题序号 1~10
 * @param puben   订阅是否使能 0：关闭订阅，1：开启订阅·
 * @param topic   订阅的topic
 * @param qos       服务等级 0~2 
 * @return int   返回：是否成功
 */
 //1. 发送指令“AT+MQTTSUBTP=pubnum,puben,topic,qos\r\n”
//2. 接收到“\r\nOK\r\n”

static int set_mqtt_subscribe_topic(unsigned char pubnum,unsigned char puben,
                                    const char* topic,unsigned char qos)
{
    //限制填入的参数
    if(pubnum == 0 || pubnum > 10)   return -1;
    if(puben != 0 && puben != 1)    return -1;
    if(topic == NULL)   return -1;
    if(qos > 2)  return -1;

    //发送AT指令
    char buf[256] = {0};
    sprintf(buf,"AT+MQTTSUBTP=%d,%d,%s,%d\r\n",pubnum,puben,topic,qos);
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0 )    return -1;
    //清除buf消息-准备接收响应信号
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)  //收到正确的应答信号
    {
        return 0;
    }
    return -1;
}




/**
 * @brief Set the mqtt mode object //设置MQTT的串口传输模式
 * 
 * @param mode   // 0(透传模式)/1(分发模式)
 * @return int 
 */
 //1. 命令："AT+MQTTMOD=mode\r\n"
//2. 接收到“\r\nOK\r\n”
static int set_mqtt_mode(unsigned char mode)
{
    //限制填入的参数
    if(mode != 0 && mode != 1)   return -1;

    //发送AT指令
    char buf[64] = {0};
    sprintf(buf,"AT+MQTTMOD=%d\r\n",mode);   
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0 )    return -1;
    //清除buf消息-准备接收响应信号
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)  //收到正确的应答信号
    {
        return 0;
    }
    return -1;
}


/**
 * @brief Set the mqtt version object //设置MQTT的版本   
 * 
 * @param version  //version: 3(3.1)/4(3.1.1 )
 * @return int   
 */
 //1. 命令："AT+MQTTVER=version\r\n"
//2. 接收到“\r\nOK\r\n”
static int set_mqtt_version(unsigned char version)
{
    //限制填入的参数
    if(version != 3 && version != 4)   return -1;

    //发送AT指令
    char buf[32] = {0};
    sprintf(buf,"AT+MQTTVER=%d\r\n",version);   
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0 )    return -1;
    //清除buf消息-准备接收响应信号
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)  //收到正确的应答信号
    {
        return 0;
    }
    return -1;
}


/**
 * @brief Set the mqtt server object  设置“MQTT服务器”的IP
 * 
 * @param ip  服务器的IP;最大128字节
 * @param port  端口号： 1~65535
 * @return int 
 */
//1. 命令："AT+MQTTSVR=ip,port\r\n"
//2. 接收到“\r\nOK\r\n”
 static int set_mqtt_server_ip(const char* ip, unsigned short port)
{
    if(NULL == ip)  return -1;
    if(strlen(ip) > 128)  return -1;
    if(port == 0)   return -1;
    char buf[256] = {0};
    sprintf(buf, "AT+MQTTSVR=%s,%d\r\n", ip, port);
    int ret = bsp_usart2_write((unsigned char*)buf, strlen(buf));
    if(ret < 0) return -1;
    
    HAL_Delay(100);      // 等待模块的响应
    Netlog("%s",buf);
    memset(buf, 0, strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf, sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    if(strstr(buf, "\r\nOK\r\n") != 0)  // 收到了正确的指令响应，
    {
        return 0;
    }
    return -1;
}

/**
 * @brief Get the mqtt clientid object 查询MQTT的客户端ID
 * 
 * @return int   
 */
 //1. 发送 “AT+MQTTCID\r\n”
 //2. 接收“\r\n+MQTTCID:<clientid>\r\n”和“\r\nOK\r\n”
static long long  get_mqtt_clientid(void)
{
    //1.发送指令 "AT+MQTTCID\r\n"
    char buf[256] = "AT+MQTTCID\r\n";
    int ret = bsp_usart2_write((unsigned char*)buf, strlen(buf));
    if(ret < 0) return -1;

    //2、接收应答信号
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);

    //3、处理应答信号 “\r\n+MQTTCID:<clientid>\r\n”和“\r\nOK\r\n”
    //3.1、查找到 “\r\nOK\r\n”
    if(strstr(buf,"\r\nOK\r\n") != 0)  //有查找到
    {
        //解析数据—— 查找到 "+MQTTCID："的指针地址
        char *p = strstr(buf, "+MQTTCID:"); //若有查找到 -》返回字符串的地址
        if(p == NULL) //未查找到
        {
            return -1;
        }
        //查找到
        p = p + strlen("+MQTTCID:"); //地址偏移

        long long clientid = 0; //客户端ID
        //将“<clientid>\r\n” 中到\r 前的“字符串”转换成“数字”
        while(*p != '\r')
        {
            //字符串 转 数字
            clientid = clientid * 10 + (*p - '0'); //"字符串"转"数字"
            p++; //指针偏移
        }
        //返回：获取到的MQTT客户端ID
        return clientid;
    }
    //若应答信号不正确
    return -1;
}



/**
 * @brief Set the mqtt clientid object  设置 MQTT的客户端ID
 * 
 * @param clientid 设置的客户端ID:最大128个字符
 * @return int 
 */
 //1. 命令："AT+MQTTCID=clientid\r\n"
//2. 接收到“\r\nOK\r\n”
static int set_mqtt_clientid(const char* clientid)
{
    //限制填入的参数
    if(clientid == NULL)   return -1;
    if(strlen(clientid) > 128)   return -1;
    //发送AT指令
    char buf[256] = {0};
    sprintf(buf,"AT+MQTTCID=%s\r\n",clientid);   
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0 )    return -1;
    //清除buf消息-准备接收响应信号
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    //验证应答信号
    if(strstr(buf,"\r\nOK\r\n") != 0)  //收到正确的应答信号
    {
        return 0;
    }
    return -1;
}


/**
 * @brief Set the mqtt username object  设置MQTT的“客户用户名”
 * 
 * @param username  客户用户名 ： 最大128字节
 * @return int    
 */
 //1. 命令："AT+MQTTUSER=username\r\n"
//2. 接收到“\r\nOK\r\n”   
static int set_mqtt_username(const char* username)
{
    if(NULL == username)  return -1;
    if(strlen(username) > 128)  return -1;
    char buf[256] = {0};
    sprintf(buf, "AT+MQTTUSER=%s\r\n", username);
    int ret = bsp_usart2_write((unsigned char*)buf, strlen(buf));
    if(ret < 0) return -1;
    
    HAL_Delay(100);      // 等待模块的响应
    Netlog("%s",buf);
    memset(buf, 0, strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    if(strstr(buf, "\r\nOK\r\n") != 0)  // 收到了正确的指令响应，
    {
        return 0;
    }
    return -1;
}


/**
 * @brief Set the mqtt password object  //设置MQTT的客户密码
 * 
 * @param password  客户密码：:最大128个字符
 * @return int 
 */
 //1. 命令："AT+MQTTPWD=password\r\n"
//2. 接收到“\r\nOK\r\n”
static int set_mqtt_password(const char* password)
{
    if(NULL == password)  return -1;
    if(strlen(password) > 128)  return -1;
    char buf[256] = {0};
    sprintf(buf, "AT+MQTTPSW=%s\r\n", password);
    int ret = bsp_usart2_write((unsigned char*)buf, strlen(buf));
    if(ret < 0) return -1;
    
    HAL_Delay(100);      // 等待模块的响应
    Netlog("%s",buf);
    memset(buf, 0, strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf, sizeof(buf));
    if(ret < 0) return -1;
    Netlog("%s",buf);
    if(strstr(buf, "\r\nOK\r\n") != 0)  // 收到了正确的指令响应，
    {
        return 0;
    }
    return -1;
}

/**
 * @brief Get the mqtt state object 查询MQTT当前的连接状态 
 * 
 * @return int   0:成功接上 ，-1：失败
 */
 //1.输入“AT+MQTTSTA\r\n” 
//2.接收“\r\nMQTTSTA:status\r\n”   
int get_mqtt_state(void)
{
    // 判断是否是指令模式
    if(command_mode == MODE_NET) //若是“网络透传模式”
    {   // 进入“AT指令模式”
        while(enter_command_mode() != 0);
    }
   char buf[128] = "AT+MQTTSTA\r\n"; 
   int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
   if(ret < 0)
    {
        while(exit_command_mode() != 0);
        return -1;
    }
    HAL_Delay(100);
    Netlog("%s",buf);
    memset(buf,0,strlen(buf));
    ret = bsp_usart2_read((unsigned char*)buf,sizeof(buf));
    if(ret < 0)
    {
        while (exit_command_mode() != 0);
        return -1;
    }
    while(exit_command_mode() != 0);     //—— 读取完数据后 回到网络透传模式(接收数据)
    Netlog("%s",buf); //打印 接收的信息  —— 调试用的 //这里不能加\r\n

    if(strstr(buf,"\r\nOK\r\n") != 0)   //收到了正确的
    {
        //strstr 查找字符串 "+MQTTSTA:\"CONNECTION\"    //这里的 \ 是区分 ""的
        if(strstr(buf,"+MQTTSTA:\"DISCONNECTION\"") != 0 )   //连接失败
        {
            return -1;
        }
        //查找到 “+MQTTSTA:\"CONNECTION\”   —— MQTT连接成功
        else if(strstr(buf, "+MQTTSTA:\"CONNECTION\"") !=0)  // 连接上了服务器
        {
            return 0;
        }
    }
    return -1;
}


/**
 * @brief  MQTT发布的“消息”  : “格式 ：消息序号，消息”
 * 
 * @param pubnum  消息"序号" 1~10
 * @param payload  "发布的消息"数组 —— 发布的信息
 * @return int 
 */
int mqtt_publish_msg(unsigned char pubnum,const char* payload)
{
    char buf[16] = {0};
    sprintf(buf,"%d,",pubnum); //消息序号在前面 
    int ret = bsp_usart2_write((unsigned char*)buf,strlen(buf));
    if(ret < 0) return ret;
    Netlog("%s",buf);
    //输出后半段的 “发布消息内容” 
    ret = bsp_usart2_write((unsigned char*)payload,strlen(payload));
    Netlog("%s",payload);
    return ret;
}

/**
 * @brief   MQTT订阅的“消息”
 * 
 * @param pbuf  存储读取数据的数组
 * @param length  读取的数据长度
 * @return int   
 */
int mqtt_get_msg(unsigned char* pbuf,unsigned int length)
{
    //读取 —— 缓冲区2中的数据
    return bsp_usart2_read(pbuf,length);
        //返回：实际读取的数据长度
}

