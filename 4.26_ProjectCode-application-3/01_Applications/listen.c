//1、app
#include "listen.h"    //“监听” —— 任务3
#include "report.h"   //任务1
//2、pro
#include "mqtt.h"
#include "log.h"
//3、Midd
#include "FreeRTOS.h"
#include "task.h"   //任务的头文件
//4、Modules
#include "drv_net.h" //4G网络模块 - MQTT的连接
#include "drv_config.h"
//5、Bsp
#include "bsp_gpio.h"

//c
#include <stdio.h>  //printf的
#include <string.h>  //memset


//1. 设备在线"ONline" 是： 给任务1 发送任务通知值(数据测量和工作模式上报)  - 上电最先执行
//2、 每60S 测量一次“MQTT的连接状态”
//3. “解析”MQTT订阅话题 “接收的报文”  ——   //监听控制的 JSON报文(订阅) ： 订阅上报的数据(话题1)，订阅控制指令(话题2)


// 任务3：定时查询4G模组和服务器的 "连接状态" ，侦听服务器 "下发的数据","解析" 数据,并且 "执行" 控制指令
void listen_task(void *arg)
{
    //4G模块的 连接状态标志位    
    int net_status = net_no_connect;  //一开始的状态 —— 为“未连接上”
    printf("Wait MQTT connect to server: ");  //打印等待连接的信息 
    unsigned int count = 0;   //记录 "尝试连接MQTT服务器" 的次数

    //一直等待到 4G模块连接成功 才退出 while循环
    while(net_status != net_connect) //连接成功 —— 才退出 (一直尝试到连接上MQTT)
    {
        net_status = get_mqtt_state();  //获取MQTT的状态(是否"在线")    
        vTaskDelay(1000);  //1s 查询一次4
        printf("%d, ", count++);   //打印 出“尝试连接”的次数
    }
    //  检测到 4G模块连接上 MQTT后
    printf("\r\n");  //打印“换行符”    
    //“设备”发送 上线的信息
    publish_connect_action("online");   //发送连接状态 —— 4G模块“在线”的 JSON字符串
    /***********“在线就”进行一次数据上报*****************/    //变为"在线"就进行一次"数据上报"和"上报工作状态"
    //获取任务1的句柄
    TaskHandle_t report =  xTaskGetHandle("Report Task");  //获取"任务1"的句柄   
    if(report != NULL)     
    {
        //给"任务1"发送任务通知值  //"测量数据"和 "上报工作"状态
      BaseType_t ret = xTaskNotify(report,ReportData | ReportWorkStatus, eSetValueWithOverwrite);
      if(ret != pdPASS)   //若任务通知发生失败
      {
        printf("Error. Failed to send notify to Report task.\r\n");
      }
    }
    /****************************************************************/
    unsigned int time = 0;   //定时的计数        
    while(1)  //循环
    {
        //定时 60s 查询一次4G模块和 MQTT服务器 的连接状态 (检测是否"还在连接")
        if((time++) >= 60000) //60s触发一次
        {
            //获取4G的连接状态
            net_status = get_mqtt_state();
            if(net_status != net_connect)
            {
                time = 60000;
            }
            else   //连接上
            {
                time = 0;  //接上重新计数
            }
        } 
        //只有 4G模块连接上时 —— 等待服务器下发的数据(MQTT接收的数据)
        /*******************************接收的报文解析************************************/
        //示例的报文“2,75,{"command":"SetRTC","device":"865661071495082","time":"2026.3.29,15:59:36"}”
        if(net_status == net_connect)  // 只有在“连接上”服务器的情况下等待服务器下发的数据才有意义 (连接上)
        {
            // 因为4G模组有可能将一帧上位机数据“截断成好几次”发送给单片机  —— 适合“不是一次性”发送完成的指令
            // 所以单片机不能依靠一次性读取一帧数据来解析，而是需要“分段接收”数据等待满足分析条件
            
            // 1.读取一个字节组装为“topicNum”(话题号)直到读到','为止      
            // 2.读取一个字节组装为"msgLength"(消息的长度)直到读到','为止
            // 3.读取数据直到“成功读到”的数据个数为msgLength这么多个(JSON的控制报文)
            // 4.“解析”接收到的数据(JSON报文)
            //加 static  避免被循环初始化
            static char step = 1;       //执行的步骤标志位  —— 分布
            static unsigned char topicNum = 0;   //话题号 —— 看订阅/发布的 参数1
            static unsigned short msgLength = 0; //报文数据的长度
            static unsigned char data[4096] = {0};   //接收的报文数据数组
            static unsigned short recvlen = 0;   //已近接收的数据长度

            //这个 数据报文是    //监听控制的 JSON报文(订阅) ： 订阅上报的数据(话题1)，订阅控制指令(话题2)
            //示例的报文“2,75,{"command":"SetRTC","device":"865661071495082","time":"2026.3.29,15:59:36"}”
            // 话题号，消息报文长度，JSON字符串(数据报文)
            switch(step)     //监听控制的 JSON报文(订阅) ： 订阅上报的数据(话题1)，订阅控制指令(话题2)
            {
                case 1:   //第一步
                {
                    char byte = 0 ; //存储接收的 1字节数据
                    //每次接收 1字节数据
                    int len = mqtt_get_msg((unsigned char*)&byte,1);   // 每次接收 1字节 (话题号)
                    //',' 前的为 读取的 话题号
                    if(len == 1 && byte != ',')
                    {
                        //话题的编号
                        topicNum = topicNum * 10 + byte - '0'; //“字符串” 转 “数字”的算法
                    }
                    //读取到 ','后面的就不是话题号数字了       
                    if(byte == ',' && (topicNum >= 1 && topicNum <= 10))
                    {
                        step = 2;   //步骤标志位换为2 —— 执行第2步
                    }
                    break;
                }
                case 2:   //第二步 
                {
                    char byte = 0 ; //存储接收的 1字节数据
                    //每次接收 1字节数据
                    int len = mqtt_get_msg((unsigned char*)&byte,1);   // 每次接收 1字节
                    //',' 前的为 读取的 报文长度
                    if(len == 1 && byte != ',')
                    {
                        //“消息报文”的长度
                        msgLength = msgLength * 10 + byte - '0'; //“字符串” 转 “数字”的算法
                    }
                    //读取到 ','后面的就是其他数据了
                    if(byte == ',' && (msgLength <= 4096))
                    {
                        step = 3;  
                    }
                    break;
                }
                case 3:   //第三步： 获取订阅主题的"JSON报文信息"
                {
                    //接收 数据字符串  //剩余读取的数据长度 = 总接收数据长度 - 已近接收的数据长度
                    //数组的 索引要改变
                    int len = mqtt_get_msg((unsigned char*)&data[recvlen],msgLength - recvlen);   // 每次接收 1字节
                    if(len > 0) //j接收的数据长度 不为0
                    {
                        recvlen = recvlen + len;  //更新已接受的数据长度
                    }
                    if(recvlen == msgLength)  //数据报文的长度 = 已接受的数据长度 (接收完成)
                    {
                        step = 4;  //执行下一般
                    } 
                    break;
                }
                case 4:   //第四步 : 解析订阅的话题1，2的"JSON报文信息"
                {
                    /***********分话题号处理************/
                    //订阅的话题1
                    if(topicNum == 1)    //"/device/param/update" “设备”解析上传的数据
                    {
                        parse_param_update((char*)data);   //解析设备上传的数据       //解析接收的“数据”
                    }
                    //订阅的话题2
                    else if(topicNum == 2)  //"/device/command/get"  “设备”获取 控制的指令
                    {
                        //解析上位机发送的控制值 JSON字符串
                        parse_command_payload((char*)data);  //“设备“ 解析获取的控制指令   // 解析MQTT发过来的“控制指令”
                    }

                    /************执行完成后(重置相关的标志位-等待解析新的数据)*********************/
                    topicNum = 0;  //话题号清0
                    msgLength = 0;  //接收的数据报文长度
                    memset(data, 0, recvlen);   //data 数组(内存)清0
                    recvlen = 0;  //已接收的数据长度 - 清0
                    step = 1;  //回到 第1步
                    /*********************************************************************/
                    break;
                }
                default: break;
            }
        }
        vTaskDelay(1); //任务让步 —— 让出cpu 1ms
    }
}




// 任务3：定时查询4G模组和服务器的 "连接状态" ，侦听服务器 "下发的数据","解析" 数据,并且 "执行" 控制指令
//优先级 1 —— “最低”  //任务的栈给大一点 - 避免栈溢出导致程序跑飞！ //2560 - 19KB
void create_listen_task(void)
{
    BaseType_t ret = xTaskCreate(listen_task, "Listen Task", 2560, NULL, 1, NULL);
    if(pdPASS != ret)
    {
        LogRecord(LOG_DEBUG, "Error. Failed to Create Listen Task.\r\n");
    }
    // else //创建任务成功 - 存储信息
    // {
    //     LogRecord(LOG_DEBUG, "OK. Success to Create Listen Task.\r\n");
    // }
}

