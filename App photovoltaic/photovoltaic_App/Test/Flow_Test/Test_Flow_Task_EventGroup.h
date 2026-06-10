#ifndef TEST_FLOW_TASK_EVENTGROUP_H
#define TEST_FLOW_TASK_EVENTGROUP_H





#undef  EXT
#ifndef TEST_FLOW_TASK_EVENTGROUP_C
#define EXT extern
#else
#define EXT
#endif




#define TEST_Flow_Task_EventGroup_TIME   50000                   //每次测试时长1000ms


extern S_Test_Flow_Info Test_Flow_Task_EventGroup_Info;          //流程测试全局变量


EXT void Test_Flow_Task_EventGroup_Init(void);

EXT void Test_Flow_Task_EventGroup(void);

EXT void Test_Flow_Task_EventGroup_Exit(void);

EXT void Test_Flow_Task_EventGroup_Buddy(void);














#endif    /*TEST_FLOW_TASK_EVENTGROUP_H*/


