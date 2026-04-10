#ifndef LISTEN_H
#define LISTEN_H

//4G模块的   网络连接的状态 :值是 “get_mqtt_state”的返回值
enum {
    net_connect    = 0,      
    net_no_connect = -1,
};



//任务3
//1. 定时检测4G模块和服务器的连接状态 —— 未接上 “继续检测”直到接上
//2. 若收到服务器下发的数据 —— 解析数据，根据JSON字符串报文， 执行“控制指令”
//测试dasdaaiugq
void create_listen_task(void);
#endif /*LISTEN_H*/
