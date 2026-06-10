#define TEST_FLOW_TASK_MESSAGE_C

#include "Inos_Api.h"
#include "Pub_Test.h"
#include "Test_Flow_Task_Message.h"




#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Inos_Print_Hex
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif



#define TEST_TASK_MESSAGE_SIZE                 (256)      ///< 定义测试消息队列大小



/// 测试全局变量：
S_Test_Flow_Info Test_Flow_Task_Message_Info;                    //流程测试全局变量

/// 以下变量建议放到一个结构体中
static Os_Message_t  xSendMsgHandle,xRecMsgHandle;              //两个全局消息队列句柄
static uint8 *pucSend, *pucRec, *pucBuddyRec; 



/// 测试初始化函数：
void Test_Flow_Task_Message_Init(void)
{
  xSendMsgHandle = Inos_Task_Message_Create(TEST_TASK_MESSAGE_SIZE);       //创建发送消息队列
  xRecMsgHandle = Inos_Task_Message_Create(TEST_TASK_MESSAGE_SIZE);        //创建接收消息队列
  pucSend = Inos_Mem_Alloc(TEST_TASK_MESSAGE_SIZE);                        //申请发送动态内存，开发者可以选择用全局缓冲区
  pucRec = Inos_Mem_Alloc(TEST_TASK_MESSAGE_SIZE);                         //申请接收动态内存，开发者可以选择用全局缓冲区
  pucBuddyRec = Inos_Mem_Alloc(TEST_TASK_MESSAGE_SIZE);                    //申请伙伴测试函数的接收内存
}

/// 测试主函数：
void Test_Flow_Task_Message(void)
{
  static uint16 SendLen = 200, RecLen = 200;
  uint16 Result;
  uint16 i = 0;
    
  memset(pucSend, 0xAA , SendLen);                                                         //每次置pucSend缓冲区不同数据
  for(i = 0; i < TEST_TASK_MESSAGE_SIZE; i++)
  {
    pucSend[i] = i;
  }
  Result = Inos_Task_Message_Send(xSendMsgHandle, pucSend, SendLen, 0);          //发送消息
  TEST_ASSERT(Result == SendLen);
//  Result = Inos_Task_Message_Send(xSendMsgHandle, pucSend, SendLen, 0);          //发送消息
//  TEST_ASSERT(Result == SendLen);
//  Result = Inos_Task_Message_Send(xSendMsgHandle, pucSend, SendLen, 0);          //发送消息
//  TEST_ASSERT(Result == SendLen);
  
  memset(pucRec , 0xBB, RecLen);                                                //保证发送接收buf数据不相同
  Result = Inos_Task_Message_Rec(xRecMsgHandle, pucRec, RecLen, TASK_MESSAGE_TIME_OUT) ;     //接收应答消息，最长等待1s（所有通信等待时间统一用一个宏定义）
  TEST_ASSERT(Result == RecLen);
  
//  memset(pucRec , 0xBB, RecLen);                                                //保证发送接收buf数据不相同
//  Result = Inos_Task_Message_Rec(xRecMsgHandle, pucRec, RecLen, TASK_MESSAGE_TIME_OUT) ;     //接收应答消息，最长等待1s（所有通信等待时间统一用一个宏定义）
//  TEST_ASSERT(Result == RecLen);
  
  TEST_ASSERT(memcmp(pucSend, pucRec, RecLen)==0);             //验证接收到的消息与发送的消息一致                                                             

}

/// 测试退出函数：
void Test_Flow_Task_Message_Exit(void)
{
  Inos_Task_Message_Delete(xSendMsgHandle);  
  Inos_Task_Message_Delete(xRecMsgHandle); 

  Inos_Mem_Free(pucSend); 
  Inos_Mem_Free(pucRec);        
  Inos_Mem_Free(pucBuddyRec );
}


/// 伙伴测试函数：
void Test_Flow_Task_Message_Buddy(void)
{
  static uint16 SendLen = 200, RecLen = 200;
  uint16 Result;
  
  Result = Inos_Task_Message_Rec(xSendMsgHandle, pucBuddyRec, RecLen, TASK_MESSAGE_TIME_OUT);       //接收消息
  TEST_ASSERT(Result == RecLen);
//  Result = Inos_Task_Message_Rec(xSendMsgHandle, pucBuddyRec, RecLen, TASK_MESSAGE_TIME_OUT);       //接收消息
//  TEST_ASSERT(Result == RecLen);
//  Result = Inos_Task_Message_Rec(xSendMsgHandle, pucBuddyRec, RecLen, TASK_MESSAGE_TIME_OUT);       //接收消息
//  TEST_ASSERT(Result == RecLen);
  
  Result = Inos_Task_Message_Send(xRecMsgHandle, pucBuddyRec, SendLen, 0);       //原样返回消息 
  TEST_ASSERT(Result == SendLen);
}







#undef TEST_FLOW_TASK_MESSAGE_C



