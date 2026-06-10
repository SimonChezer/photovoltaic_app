#ifndef TEST_FLOW_TASK_MESSAGE_H
#define TEST_FLOW_TASK_MESSAGE_H





#undef  EXT
#ifndef TEST_FLOW_TASK_MESSAGE_C
#define EXT extern
#else
#define EXT
#endif




#define TEST_Flow_Task_Message_TIME   60000                         //每次测试时长1000ms
#define TASK_MESSAGE_TIME_OUT         1000                          //消息队列超时时间


extern S_Test_Flow_Info Test_Flow_Task_Message_Info;                    //流程测试全局变量


EXT void Test_Flow_Task_Message_Init(void);

EXT void Test_Flow_Task_Message(void);

EXT void Test_Flow_Task_Message_Exit(void);

EXT void Test_Flow_Task_Message_Buddy(void);














#endif    /*TEST_FLOW_TASK_MESSAGE_H*/


