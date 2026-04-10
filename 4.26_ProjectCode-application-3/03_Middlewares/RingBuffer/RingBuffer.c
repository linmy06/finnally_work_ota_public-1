#include "RingBuffer.h"
#include "errno.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// 静态函数声明（内部实现，外部不可调用）
static int RingBufferWrite(struct RingBuffer *ptbuf, const unsigned char *src, unsigned int length);
static int RingBufferRead(struct RingBuffer *ptbuf, unsigned char *dst, unsigned int length);
static int RingBufferClear(struct RingBuffer *ptbuf);
static int RingBufferFree(struct RingBuffer *ptbuf);

/**
 * @brief 创建并初始化环形缓冲区
 * @param length 缓冲区分配的内存大小（字节）
 * @return NULL表示创建失败，非NULL表示成功返回缓冲区句柄
 */
struct RingBuffer *RingBufferNew(unsigned int length)
{
    struct RingBuffer *ptbuf;
    // 长度为0直接返回错误
    if(0 == length)     return NULL;
    
    // 分配缓冲区控制结构体内存
    ptbuf = (struct RingBuffer*)malloc(sizeof(struct RingBuffer));
    if(NULL == ptbuf)   return NULL;
    // 若原有内存未释放则先释放（避免内存重复）
    if(NULL != ptbuf->info.pHead)
    {
        free(ptbuf->info.pHead);
    }
    // 分配缓冲区数据内存
    ptbuf->info.pHead = (unsigned char*)malloc(length);
    if(NULL == ptbuf->info.pHead) 
    {
        return NULL;
    }
    // 初始化有效数据区指针：初始无有效数据
    ptbuf->info.pValid = ptbuf->info.pValidEnd = ptbuf->info.pHead;
    ptbuf->info.pEnd = ptbuf->info.pHead + length; // 计算缓冲区结束地址
    ptbuf->info.nValidLength = 0;                  // 初始有效数据长度为0
    ptbuf->info.nBufferLength = length;            // 记录缓冲区总长度
    
    // 绑定操作函数指针
    ptbuf->Write = RingBufferWrite;
    ptbuf->Read = RingBufferRead;
    ptbuf->Clear = RingBufferClear;
    ptbuf->Free = RingBufferFree;
    
    return ptbuf;
}

/**
 * @brief 释放环形缓冲区内存
 * @param ptbuf 缓冲区句柄
 * @return 0表示成功，-1表示失败
 */
static int RingBufferFree(struct RingBuffer *ptbuf)
{
    // 参数合法性检查
    if(ptbuf == NULL)           return -1;
    if(ptbuf->info.pHead==NULL) return -1;
    
    // 释放数据内存
    free((unsigned char*)ptbuf->info.pHead);
    
    // 清空指针（避免野指针）
    ptbuf->info.pHead = NULL;
    ptbuf->info.pValid = NULL;
    ptbuf->info.pValidEnd = NULL;
    ptbuf->info.pEnd = NULL;
    ptbuf->info.nValidLength = 0;
    
    // 释放控制结构体内存
    free((struct RingBuffer *)ptbuf);
    return 0;
}

/**
 * @brief 向环形缓冲区写入数据
 * @param ptbuf 缓冲区句柄
 * @param src 待写入数据的起始地址
 * @param length 待写入数据长度（字节）
 * @return 成功返回写入长度，失败返回-1
 */
static int RingBufferWrite(struct RingBuffer *ptbuf, const unsigned char *src, unsigned int length)
{
    unsigned int len1 = 0, len2 = 0; // 分段写入时的两段长度
    unsigned int move_len = 0;       // 数据覆盖时需要移动的有效数据起始位置长度
    
    // 合法性检查：写入长度超限或缓冲区未初始化
    if(length > ptbuf->info.nBufferLength)
    {
        return -1;
    }
    if(ptbuf->info.pHead==NULL)
    {
        return -1;
    }
    
    // 分段写入处理：写入数据超出缓冲区末端，分为两段写入
    if( (ptbuf->info.pValidEnd + length) > ptbuf->info.pEnd )
    {
        len1 = (unsigned)(ptbuf->info.pEnd - ptbuf->info.pValidEnd); // 第一段：当前尾到缓冲区结尾
        len2 = length - len1;                                       // 第二段：剩余数据（绕回起始）
        
        memcpy((unsigned char*)ptbuf->info.pValidEnd, src, len1);    // 拷贝第一段数据
        memcpy((unsigned char*)ptbuf->info.pHead, src + len1, len2); // 拷贝第二段数据
        
        ptbuf->info.pValidEnd = ptbuf->info.pHead + len2;            // 更新有效数据尾地址
    }
    else
    {
        // 无需分段，直接拷贝数据
        memcpy((unsigned char*)ptbuf->info.pValidEnd, src, length);
        ptbuf->info.pValidEnd = ptbuf->info.pValidEnd + length;      // 更新有效数据尾地址
    }
    
    // 处理缓冲区满的情况：写入后超出总长度，需要覆盖旧数据
    if( (ptbuf->info.nValidLength + length) > ptbuf->info.nBufferLength )
    {
        // 计算需要覆盖的旧数据长度
        move_len = ptbuf->info.nValidLength + length - ptbuf->info.nBufferLength;
        // 分段移动有效数据起始位置（绕回情况）
        if( (ptbuf->info.pValid + move_len) > ptbuf->info.pEnd )
        {
            len1 = (unsigned)(ptbuf->info.pEnd - ptbuf->info.pValid);
            len2 = move_len - len1;
            
            ptbuf->info.pValid = ptbuf->info.pHead + len2;            // 更新有效数据起始地址
        }
        else
        {
            // 无需绕回，直接移动起始位置
            ptbuf->info.pValid = ptbuf->info.pValid + move_len;
        }
        
        ptbuf->info.nValidLength = ptbuf->info.nBufferLength; // 缓冲区已满
    }
    else
    {
        // 缓冲区未满，累加有效数据长度
        ptbuf->info.nValidLength = ptbuf->info.nValidLength + length;
    }
    
    return (int)length; // 返回实际写入长度
}

/**
 * @brief 从环形缓冲区读取数据
 * @param ptbuf 缓冲区句柄
 * @param dst 存储读取数据的起始地址
 * @param length 期望读取的数据长度（字节）
 * @return 成功返回实际读取长度，失败返回-1
 */
static int RingBufferRead(struct RingBuffer *ptbuf, unsigned char *dst, unsigned int length)
{
    unsigned int len1 = 0, len2 = 0; // 分段读取时的两段长度
    
    // 合法性检查：缓冲区未初始化或无有效数据
    if(ptbuf->info.pHead==NULL)     return -1;
    if(ptbuf->info.nValidLength==0) return -1;
    
    // 读取长度超过有效数据长度时，只读取全部有效数据
    if(length > ptbuf->info.nValidLength)
    {
        length = ptbuf->info.nValidLength;
    }
    
    // 分段读取处理：读取数据超出缓冲区末端，分为两段读取
    if( (ptbuf->info.pValid + length) > ptbuf->info.pEnd )
    {
        len1 = (unsigned int)(ptbuf->info.pEnd - ptbuf->info.pValid); // 第一段：当前起始到缓冲区结尾
        len2 = length - len1;                                         // 第二段：剩余数据（绕回起始）
        
        memcpy(dst, (unsigned char*)ptbuf->info.pValid, len1);        // 拷贝第一段数据
        memcpy(dst + len1, (unsigned char*)ptbuf->info.pHead, len2);  // 拷贝第二段数据
        
        ptbuf->info.pValid = ptbuf->info.pHead + len2;                // 更新有效数据起始地址
    }
    else
    {
        // 无需分段，直接拷贝数据
        memcpy(dst, (unsigned char*)ptbuf->info.pValid, length);
        ptbuf->info.pValid = ptbuf->info.pValid + length;              // 更新有效数据起始地址
    }
    
    // 减少有效数据长度
    ptbuf->info.nValidLength -= length;
    
    return (int)length; // 返回实际读取长度
}

/**
 * @brief 清空环形缓冲区
 * @param ptbuf 缓冲区句柄
 * @return 0表示成功，-1表示失败
 */
static int RingBufferClear(struct RingBuffer *ptbuf)
{
    // 参数合法性检查
    if(ptbuf == NULL)           return -1;
    if(ptbuf->info.pHead==NULL) return -1;
    // 缓冲区内存数据清零
    if(ptbuf->info.pHead != NULL)
    {
        memset(ptbuf->info.pHead, 0, ptbuf->info.nBufferLength);
    }
    
    // 重置有效数据指针和长度，恢复初始状态
    ptbuf->info.pValid = ptbuf->info.pValidEnd = ptbuf->info.pHead;
    ptbuf->info.nValidLength = 0;
    return 0;
}
