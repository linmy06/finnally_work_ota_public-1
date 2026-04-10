
# 4G模组的消息报文
topicnum，data[8192],4096

data 有无被分包发送？ 上位机发送消息的时候，要加上消息的字符长度，
上位机发送的预期消息：


```c
}  //JSON格式文件
"device": "user01",
"fileName": "xxx.bin",
"fileLength”: 65536,
"version": ".0.1"
}


实际上位机发送：
strlen(payload),payload

4G模块给单片机的数据格式（要解析的数据）：

topicnum,strlen(payload),payload