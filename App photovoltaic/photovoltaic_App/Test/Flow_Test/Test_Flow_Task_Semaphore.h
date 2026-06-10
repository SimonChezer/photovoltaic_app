#ifndef TEST_FLOW_TASK_SEMAPHORE_H
#define TEST_FLOW_TASK_SEMAPHORE_H





#undef  EXT
#ifndef TEST_FLOW_TASK_SEMAPHORE_C
#define EXT extern
#else
#define EXT
#endif




#define TEST_Flow_Task_Semaphore_TIME   60000                   //每次测试时长1000ms
#define TASK_SEMAPHORE_TIME_OUT         1000                          //消息队列超时时间


extern S_Test_Flow_Info Test_Flow_Task_Semaphore_Info;          //流程测试全局变量


EXT void Test_Flow_Task_Semaphore_Init(void);

EXT void Test_Flow_Task_Semaphore(void);

EXT void Test_Flow_Task_Semaphore_Exit(void);

EXT void Test_Flow_Task_Semaphore_Buddy(void);




















#endif    /*TEST_FLOW_TASK_SEMAPHORE_H*/


