#ifndef __RING_BUFFER_H
#define __RING_BUFFER_H

/**
 * @brief 环形缓冲区核心信息结构体
 * 用于存储缓冲区的内存地址、长度、有效数据范围等基础信息
 */
typedef struct RingBuffInfo{
    unsigned char *pHead;          // 缓冲区内存起始地址
    unsigned char *pEnd;           // 缓冲区内存结束地址（pHead + 总长度）
    unsigned char *pValid;         // 有效数据的起始地址
    unsigned char *pValidEnd;      // 有效数据的结束地址
    unsigned int  nBufferLength;   // 缓冲区总长度（字节）
    unsigned int  nValidLength;    // 缓冲区中有效数据的长度（字节）
}RingBuffInfo;

/**
 * @brief 环形缓冲区操作结构体
 * 封装缓冲区信息和操作函数指针，提供统一的操作接口
 */
typedef struct RingBuffer{
    RingBuffInfo info;                     
    //函数指针部分： 参数 ： 缓冲区对象，写入/读取的数组 ，数据的长度
    int         (*Write)(struct RingBuffer *ptbuf, const unsigned char *src, unsigned int length); // 写入数据函数指针
    int         (*Read)(struct RingBuffer *ptbuf, unsigned char *dst, unsigned int length);       // 读取数据函数指针
    int         (*Clear)(struct RingBuffer *ptbuf);                                               // 清空缓冲区函数指针
    int         (*Free)(struct RingBuffer *ptbuf);                                                // 释放缓冲区函数指针
    struct RingBuffer *next;               // 链表节点指针（用于缓冲区链表扩展）
}RingBuffer;

/**
 * @brief 创建并初始化环形缓冲区
 * @param length 缓冲区总长度（字节）
 * @return 成功返回RingBuffer结构体指针，失败返回NULL
 */
struct RingBuffer *RingBufferNew(unsigned int length);

#endif /* __DRV_BUFFER_H */
