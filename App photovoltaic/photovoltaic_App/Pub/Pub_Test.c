#define PUB_TEST_C
//#include "Pub.h"
#include <String.h>
#include "Inos_Api.h"
#include "Pub_Test.h"

//#include "Pub_Debug.h"

#ifdef COMP_REDEF_EN
#ifndef COMP_REDEF_DIS
#line __LINE__ "PUB_TEST_C"
#endif
#endif


#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#else
#define DEBUG_PRINT(...)
#endif

#ifdef UNIT_TEST_EN

#define MAX_STUB_FUNC_NUM 20 ///<一个测试流程最多20个桩函数
#define MAX_TEST_NAME_LEN 50 ///<测试名最大长度
#define MAX_TEST_FUNC_NAME_LEN 50 ///<函数名最大长度，指正常函数名字，不是桩函数名字



//条件等待,注意Condition中的全局变量必须是Volatile类型
#define OS_Core_Wait(Condition)\
do{ while(!(Condition))\
      OS_Task_Switch_Proc();\
  }while(0)


#define OS_Waitfor OS_Core_Wait




///记录测试的相关信息
typedef struct
{
  uint8 Head;
  
  char Test_Name[MAX_TEST_NAME_LEN]; ///<单元测试的名字
  char Func_Name[MAX_STUB_FUNC_NUM][MAX_TEST_FUNC_NAME_LEN];///<记录打桩了的函数名字
  uint8 Func_Num; ///<打桩的函数个数
  
  uint32 Counts;  ///<TEST_ASSERT调用次数
  uint32 Err_Counts; ///<TEST_ASSERT出现错误断言次数
  
  uint8 Tail; 
}S_Test_Info;

S_Test_Info Test_Info = {CHK_BYTE, {0}, {{0}}, 0, 0, 0, CHK_BYTE}; ///<存放测试信息 


extern void OS_Assert_Failed(const char File[],const char Function[],uint16 Line);


//任务切换，啥也不干
void OS_Task_Switch_Proc(void)
{
  Inos_Task_DelayMs(1);
}

/**
* 初始化测试信息，总测试函数开始处调用，单个单元测试函数中不要调用
*/
void Init_Test_Info(void)
{
  memset(&Test_Info, 0, sizeof(Test_Info));
  SET_HT(Test_Info);  
}

/**
* 打印测试的结果信息
*/
void Print_Test_Result(void)
{
  DEBUG_PRINT("Tests result: counts = %d, error counts = %d\r\n", Test_Info.Counts, Test_Info.Err_Counts);
  
}

/**
* 开始一个检测流程
* @param[in] pTest_Name 测试流程的名字，一般使用该测试流程的函数名
*/
void Start_Test(const char *pTest_Name) 
{
  if(strlen(pTest_Name) + 1 >= MAX_TEST_NAME_LEN)
  {
    ASSERT_FAILED();
    return;
  }  

  memset(&Test_Info.Test_Name, 0, sizeof(Test_Info.Test_Name));  
  memset(&Test_Info.Func_Name, 0, sizeof(Test_Info.Func_Name));
  Test_Info.Func_Num = 0;
  str_cpy(Test_Info.Test_Name, (char *)pTest_Name, Test_Info.Test_Name, sizeof(Test_Info.Test_Name)); ///<记录下测试的名字
  
  DEBUG_PRINT("\r\nStart Test:%s\r\n", Test_Info.Test_Name);
}

/**
* 判断检测相关信息是否正确
*/
uint8 Chk_Test_Info(void)
{
  uint8 i;

  if(CHK_HT(Test_Info) EQ 0)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  for(i = 0; i < MAX_STUB_FUNC_NUM; i ++)
  {
    if(Test_Info.Func_Name[i][MAX_TEST_FUNC_NAME_LEN - 1] != 0)
    {
      ASSERT_FAILED();
      return 0;
    }
  }
  
  return 1;
}

/**
* 判断一个函数是否需要使用桩函数替代
* @param[in] pFunc_Name 函数名字
* @return   需要使用桩函数返回1，否则返回0
*/
uint8 Chk_Stub_Func(const char * pFunc_Name)
{
  uint8 i;
  
  for(i = 0; i < MAX_STUB_FUNC_NUM && i < Test_Info.Func_Num; i ++)
  {    
    if(strcmp((const char *)Test_Info.Func_Name[i], pFunc_Name) EQ 0)
      return 1;
  }
  
  return 0;
}

/**
* 判断传入的测试流程名是否是当前测试流程名
* @param[in] pTest_Name 测试流程名
* @return   是当前测试流程返回1，否则返回0
*/
uint8 Chk_Test_Name(const char * pTest_Name)
{
  if(strcmp(pTest_Name, Test_Info.Test_Name) EQ 0)
    return 1;
  else
    return 0;
}

/**
* 获取当前测试的名字
* @return   返回测试名字指针
*/
char *Get_Test_Name(void)
{
  return Test_Info.Test_Name;
}

/**
* 启用一个桩函数
* @param[in] pFunc_Name 函数名字，启用后，系统自动使用Stub_原函数名替代，同时原函数调用处必须使用宏STUB0或STUB1打桩
* @return   返回成功返回1，失败返回0
*/
uint8 Stub_Add(const char * pFunc_Name)
{
  uint8 Re;
  
  if(Chk_Test_Info() EQ 0)
    return 0;
  
  if(strlen(pFunc_Name) + 1 >= MAX_TEST_FUNC_NAME_LEN)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  if(Test_Info.Func_Num >= MAX_STUB_FUNC_NUM)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  Re = str_cpy(Test_Info.Func_Name[Test_Info.Func_Num], (char *)pFunc_Name, \
               Test_Info.Func_Name[Test_Info.Func_Num], sizeof(Test_Info.Func_Name[Test_Info.Func_Num]));
  
  Test_Info.Func_Num ++;
  
  return Re;

}

/**
* 用于测试的断言函数
* @param[in] Condition 测试条件，为假时记录错误信息
* @param[in] File 测试的文件
* @param[in] Func 测试的函数
* @param[in] Line 断言所在的行号
* @return   返回成功返回1，失败返回0
*/
void Test_Assert(uint8 Condition,const char File[],const char Func[], uint16 Line)
{
  Test_Info.Counts++;
  if(!Condition)
  {
    Inos_Print("Test error");
    OS_Assert_Failed(File, Func, Line); 
    Test_Info.Err_Counts++;
  }
}

/**
* 用于调用测试用例函数
* @param[in] pTest_Func 测试函数指针
* @param[in] pTest_Flow_Info 流程测试变量指针
* @return   无
*/
void Test_Case(const char Test_Case_Name[], T_pTest_Func pTest_Func)
{
  Start_Test(Test_Case_Name); 
  (*pTest_Func)();
  
}

#define TEST_TIME_OUT  (MS_TIMER >= pTest_Flow_Info->Ms_Timer + pTest_Flow_Info->Test_Ms_Counts && \
                        MS_TIMER >= pTest_Flow_Info->Buddy_Ms_Timer + pTest_Flow_Info->Test_Ms_Counts)

/**
* 用于调用流程测试的主函数
* @param[in] Test_Flow_Name 测试流程名称
* @param[in] pTest_Init_Func 测试处初始化函数指针
* @param[in] pTest_Func 测试函数指针
* @param[in] pTest_Flow_Info 流程测试变量指针
* @param[in] Test_Ms_Counts 测试时长,ms
* @return   无
*/
void Test_Flow(const char Test_Flow_Name[], T_pTest_Func pTest_Func_Init, T_pTest_Func pTest_Func, T_pTest_Func pTest_Func_Exit, S_Test_Flow_Info *pTest_Flow_Info, uint16 Test_Ms_Counts)
{
  
  if(pTest_Flow_Info->Init_Flag EQ 0) //第一次进入初始化，以后永远不再进入
  {   
    pTest_Flow_Info->Test_Ms_Counts = Test_Ms_Counts;
    pTest_Flow_Info->Init_Flag = 1;
    
    pTest_Flow_Info->Head = CHK_BYTE;
    pTest_Flow_Info->Tail = CHK_BYTE;
  }
  
  if(pTest_Flow_Info->Head != CHK_BYTE || pTest_Flow_Info->Tail != CHK_BYTE)
  {
    DEBUG_PRINT("%s 测试信息被破坏", Test_Flow_Name);
    TEST_ASSERT(0);
  }
  
  if(pTest_Flow_Info->Entry_Flag != 0) //防止重复进入
    return;
  
  if(pTest_Func_Init != (T_pTest_Func)0) //调用进入函数，主要是初始化全局变量或申请资源
    (*pTest_Func_Init)();
  
  pTest_Flow_Info->Entry_Flag = 1;

  OS_Waitfor(pTest_Flow_Info->Buddy_Entry_Flag == 1); //等待测试伙伴函数进入

  
  pTest_Flow_Info->Ms_Timer = MS_TIMER;
  
  Start_Test(Test_Flow_Name); 
  
  while(1)
  {
    (*pTest_Func)();
    
    if(TEST_TIME_OUT) //超时判断
      break;
  }
  
  OS_Waitfor(pTest_Flow_Info->Buddy_Entry_Flag == 0); //等待测试伙伴函数结束
  
  if(pTest_Func_Exit != (T_pTest_Func)0) //调用退出函数释放资源
    (*pTest_Func_Exit)();  
  
  pTest_Flow_Info->Entry_Flag = 0;
  
}

/**
* 用于调用流程测试的伙伴测试函数
* @param[in] pBuddy_Test_Func 伙伴测试函数指针
* @param[in] pTest_Flow_Info 流程测试变量指针
* @return   无
*/
void Test_Flow_Buddy(T_pTest_Func pBuddy_Test_Func, S_Test_Flow_Info *pTest_Flow_Info)
{
  
  if(pTest_Flow_Info->Buddy_Entry_Flag != 0)
    return;
  
  pTest_Flow_Info->Buddy_Entry_Flag = 1;
    
  OS_Waitfor(pTest_Flow_Info->Entry_Flag == 1);  //等待测试函数进入

    
  pTest_Flow_Info->Buddy_Ms_Timer = MS_TIMER;
  
  while(1)
  {
    (*pBuddy_Test_Func)();
    
    if(TEST_TIME_OUT) //超时判断
      break;
    
  }

  pTest_Flow_Info->Buddy_Entry_Flag = 0;  
  
}
#endif

#undef PUB_TEST_C

