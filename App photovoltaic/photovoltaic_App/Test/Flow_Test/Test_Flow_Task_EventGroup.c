#define TEST_FLOW_TASK_EVENTGROUP_C

#include "Inos_Api.h"
#include "Pub_Test.h"
#include "Test_Flow_Task_EventGroup.h"




#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Inos_Print_Hex
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif



S_Test_Flow_Info Test_Flow_Task_EventGroup_Info;                    //流程测试全局变量

#define TASK_EVENTGROUP_BIT0         (Os_Ueventbits_t)(0x00000001 << 0) //事件0
#define TASK_EVENTGROUP_BIT1         (Os_Ueventbits_t)(0x00000001 << 1) //事件1
#define TASK_EVENTGROUP_BIT2         (Os_Ueventbits_t)(0x00000001 << 2) //事件2
#define TASK_EVENTGROUP_BIT3         (Os_Ueventbits_t)(0x00000001 << 3) //事件3



/// 以下变量建议放到一个结构体中
static Os_Event_t xEventGroup;


/// 测试初始化函数：
void Test_Flow_Task_EventGroup_Init(void)
{
  //创建事件组
  xEventGroup = Inos_Task_Event_Create();
  TEST_ASSERT((xEventGroup != INOS_HANDLE_ERR));
  
}

/// 测试主函数：
void Test_Flow_Task_EventGroup(void)
{
  Os_Ueventbits_t Bits;
  
  Bits = Inos_Task_Event_Wait_AndBits_RdClr(xEventGroup, TASK_EVENTGROUP_BIT0, INOS_MAX_DELAY_MS); 
  if(Bits & TASK_EVENTGROUP_BIT0)  //BIT0
  {
    /// 事件0处理
    DEBUG_PRINT("Event Group Send,Event=0----------->\r\n");  
  }
  else
  {
    TEST_ASSERT(0);
  }
  Bits = Inos_Task_Event_Wait_AndBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT0, 0); 
  if(Bits & TASK_EVENTGROUP_BIT0)  //BIT0
  {
    TEST_ASSERT(0);
  }

  Bits = Inos_Task_Event_Wait_AndBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT1, 0);
  if(Bits & TASK_EVENTGROUP_BIT1)  //BIT1
  {
    /// 事件0处理
    DEBUG_PRINT("Event Group Send,Event=1----------->\r\n");  
    
    Bits = Inos_Task_Event_Wait_AndBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT1, 0);
    if(!(Bits & TASK_EVENTGROUP_BIT1))  //BIT1
    {
      TEST_ASSERT(0);
    }
    
    Inos_Task_Event_ClrBits(xEventGroup, TASK_EVENTGROUP_BIT1);
    
    Bits = Inos_Task_Event_Wait_AndBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT1, 0);
    if(Bits & TASK_EVENTGROUP_BIT1)  //BIT1
    {
      TEST_ASSERT(0);
    }
    
  }
  
  Bits = Inos_Task_Event_Wait_AndBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT2, 0);
  if(!(Bits & TASK_EVENTGROUP_BIT2))  //BIT2
  {
    TEST_ASSERT(0);
  }
  
  Bits = Inos_Task_Event_Wait_AndBits_RdClr(xEventGroup, TASK_EVENTGROUP_BIT2, 0);
  if(!(Bits & TASK_EVENTGROUP_BIT2))  //BIT2
  {
    TEST_ASSERT(0);
  }
  
  
  
  Bits = Inos_Task_Event_Wait_OrBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT2|TASK_EVENTGROUP_BIT3, 0);
  if(!(Bits == TASK_EVENTGROUP_BIT3))  //BIT3
  {
    TEST_ASSERT(0);
  }
  
  Bits = Inos_Task_Event_Wait_AndBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT2|TASK_EVENTGROUP_BIT3, 0);
  #if (APP_DEPEND_OS_VER & 0x4000)
    if(Bits)  //BIT3
    {
      TEST_ASSERT(0);
    }
  #else
    if(!(Bits == TASK_EVENTGROUP_BIT3))  //BIT3
    {
      TEST_ASSERT(0);
    }
  #endif
  
  Bits = Inos_Task_Event_Wait_OrBits_RdClr(xEventGroup, TASK_EVENTGROUP_BIT2|TASK_EVENTGROUP_BIT3, 0);
  if(!(Bits == TASK_EVENTGROUP_BIT3))  //BIT3
  {
    TEST_ASSERT(0);
  }

  Bits = Inos_Task_Event_Wait_OrBits_Rd(xEventGroup, TASK_EVENTGROUP_BIT2|TASK_EVENTGROUP_BIT3, 0);
  if(Bits & TASK_EVENTGROUP_BIT3)  //BIT3
  {
    TEST_ASSERT(0);
  }

}

/// 测试退出函数：
void Test_Flow_Task_EventGroup_Exit(void)
{
  Inos_Task_Event_Delete(xEventGroup);  
}


/// 伙伴测试函数：
void Test_Flow_Task_EventGroup_Buddy(void)
{
  Inos_Task_Event_SetBits(xEventGroup, TASK_EVENTGROUP_BIT3|TASK_EVENTGROUP_BIT2|TASK_EVENTGROUP_BIT1|TASK_EVENTGROUP_BIT0);  
  Inos_Task_DelayMs(2000);
  //Inos_Task_Event_SetBits(xEventGroup, TASK_EVENTGROUP_BIT0);  
  //Inos_Task_DelayMs(2000);
  //Inos_Task_Event_SetBits(xEventGroup, TASK_EVENTGROUP_BIT1);  
  
}


















#undef TEST_FLOW_TASK_EVENTGROUP_C

