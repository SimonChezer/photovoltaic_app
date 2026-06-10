#define TEST_FLOW_TASK_SEMAPHORE_C


#include "Inos_Api.h"
#include "Pub_Test.h"
#include "Test_Flow_Task_Semaphore.h"





#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Debug_Buf_Print
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif




/// 测试全局变量：
S_Test_Flow_Info Test_Flow_Task_Semaphore_Info;                    //流程测试全局变量

/// 以下变量建议放到一个结构体中
static Os_MutexSem_t xMutexSemaphore;



/// 测试初始化函数：
void Test_Flow_Task_Semaphore_Init(void)
{
  //创建互斥信号量
  xMutexSemaphore = Inos_Task_MutexSem_Create();
  
}

/// 测试主函数：
void Test_Flow_Task_Semaphore(void)
{
  Os_Ubool_t Result;

  Result = Inos_Task_MutexSem_Take(xMutexSemaphore,TASK_SEMAPHORE_TIME_OUT);
  if(Result == INOS_TRUE)
  {
    Inos_Task_DelayMs(200);
    Result = Inos_Task_MutexSem_Give(xMutexSemaphore);	      //释放信号量
    TEST_ASSERT(Result);
  }
  else
  {
    TEST_ASSERT(0);
  }

}

/// 测试退出函数：
void Test_Flow_Task_Semaphore_Exit(void)
{
  Inos_Task_MutexSem_Delete(xMutexSemaphore);  
  Inos_Task_MutexSem_Delete(xMutexSemaphore); 
}

/// 伙伴测试函数：
void Test_Flow_Task_Semaphore_Buddy(void)
{
  Os_Ubool_t Result;

  Result = Inos_Task_MutexSem_Take(xMutexSemaphore,TASK_SEMAPHORE_TIME_OUT);
  if(Result == INOS_TRUE)
  {
    Inos_Task_DelayMs(200);
    Result = Inos_Task_MutexSem_Give(xMutexSemaphore);	      //释放信号量
    TEST_ASSERT(Result);
  }
  else
  {
    TEST_ASSERT(0);
  }
}














#undef TEST_FLOW_TASK_SEMAPHORE_C

