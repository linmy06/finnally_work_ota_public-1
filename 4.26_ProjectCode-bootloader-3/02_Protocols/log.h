#ifndef _LOG_H
#define _LOG_H

//日志打印信息文件

//[日期][类型]:<函数名>[行号]\n
//{内容}\n


//log的日志类型
typedef enum 
{
    LOG_DEBUG = 0, //bug调试
    LOG_ERROR,      //错误 //1
    LOG_WARNING,   //警告  //2
    LOG_NOTICE,     //重要提示 
    LOG_INOF,       //普通信息
    LOG_DATA,       //数据打印
}logType_t;


//log的消息打印
void log_record(logType_t log_type,const char* function,unsigned int line,const char* data);

//宏替换
#define LogRecord(log_type,Data)  \
 log_record(log_type,__FUNCTION__,__LINE__,Data)

#endif /*_LOG_H*/

