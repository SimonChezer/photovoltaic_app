#ifndef TEST_APP_MESSAGE_H
#define TEST_APP_MESSAGE_H





#undef  EXT
#ifndef TEST_APP_MESSAGE_C
#define EXT extern
#else
#define EXT
#endif




#define TEST_App_Message_TIME       100000           ///< 每次测试时长1000ms
#define TEST_APP_MESSAGE_BUF_SIZE   2048             ///< 消息接收发送缓冲区大小
#define TEST_METER_COM_TIME         10000            ///< 抄读基表数据间隔时间
#define TEST_METER_COM_TIMEOUT      3000            ///< 基表通信超时间
#define TEST_METER_PUSH_REC         1000            ///< 接收推送消息队列最大时间间隔

#define TEST_METER_ESAM_TIME        5000            ///< ESAM读取时间间隔
#define TEST_METER_ESAM_REC         1000            ///< 接收ESAM消息队列最大时间间隔



EXT void Test_Api_App_Message(void);










#endif    /*TEST_APP_MESSAGE_H*/


