#ifndef PUB_TEST_H
#define PUB_TEST_H

#include "Pub.h"

#undef EXT
#ifdef PUB_TEST_C
#define EXT
#else
#define EXT extern
#endif

#define UNIT_TEST_EN                   1 ///<单元测试开关
/**
* 单元测试与流程测试说明：
* 一个C文件对应一个Test_文件名.c的测试文件，该c文件下写所有针对该c文件的单元测试与集成测试的桩函数与测试函数

一、对需要测试的源文件的修改
在所有需要打桩的地方使用宏STUB0和STUB1来插入桩函数,STUB0用于插入无入口参数的桩函数，STUB1用于插入有入口参数的桩函数。
一般情况下，进行单元测试只需要对本模块下调用的函数打桩。进行流程和集成测试则可能需要对其他模块调用的函数打桩
桩函数与被替换函数的函数定义形式是完全一样的，只是在函数名前加增加Stub_前缀（跨模块打桩不受此限制）。
 
假设有 xxx.c文件:
#define XXX_C
uint8 Func_A(void) //无入口参数的函数
{
  return ...
}

uint16 Func_B(uint8 a, uint8 b) //有入口参数的函数
{

  return ...
  
}

uint8 Func_C(uint8 a)
{
  uint16 i, re;

  Func_D();  ///<此函数定义在YYY.C中，假设此函数内部调用了Func_E，假设测试的需求需要对Func_D调用Func_E处打桩，而不直接对Func_D打桩,以下会讲解怎么跨模块打桩

  i = STUB0(Func_A);          //正常情况下执行Func_A函数，启用桩函数后则调用Stub_Func_A
  re = STUB1(Func_B, 1, 2);   //正常情况下调用Func_B(1,2)，启用桩函数后则调用Stub_Func_B(1,2)
  return re;
}
#undef XXX_C

二、定义测试文件
新建XXX.c对应的测试文件Test_XXX.c:
#ifdef XXX_C ///<此处的宏必须与XXX.c文件起始行的宏一致
static uint8 Stub_Func_A(void)
{
  //此处填充打桩的测试代码
}

static uint8 Stub_Func_B(uint8 a, uint8 b)
{
   //此处填充打桩的测试代码
}

//----------------以下定义跨模块打桩的函数,不要加static，这些函数由另外模块的桩函数调用--------------
///Func_E函数的跨模块桩函数，可以理解为会在Func_E的桩函数Stub_Func_E中调用该函数，统一命名方式为 测试名_Stub_函数名
uint8 Test_Func_1_Stub_Func_E(void)  
{
  //此处填充打桩的测试代码  
}


//----------------以下是测试函数,不要加static---------------
void Test_Func_C_0(void) ///<测试用例，一个单元测试或者一个流程测试都可以这样写
{
  Start_Test("Test_Func_0");  ///<启动一个测试，传入测试的名字，一般取测试函数的名字，也可以用Start_Test(__FUNCTION__);
  
  Stub_Add("Func_A"); ///<在这里要调用Stub_Add函数增加桩函数，没有增加的话，桩函数不会起到替代作用，还是调用原函数
  Stub_Add("Func_B");
  TEST_ASSERT(Func_C(1,2) == 10); ///<执行Func_C会自动调用Stub_Func_A和Stub_Func_B两个函数

}

///<这个函数是跨模块打桩
void Test_Func_C_1(void) ///<测试用例，一个单元测试或者一个流程测试都可以这样写
{
  Start_Test("Test_Func_1");  ///<启动一个测试，传入测试的名字，一般取测试函数的名字
  
  ///此测试用例不对Func_A和Func_B打桩，而直接对Func_E打桩,因为是Func_C再调用了Func_E,因此需要在YYY.c中Func_C调用Func_E处打桩。Func_E的桩函数定义在Test_YYY.c中
  Stub_Add("Func_E"); 
                      
  TEST_ASSERT(Func_C(1,2) == 10); 

}

//所有该c文件下的测试函数在这里统一调用
void Test_XXX(void)
{
  Test_Func_C_0();
  Test_Func_C_1();
  ...
}
#endif

三、跨模块打桩
以上提到需要跨模块对Func_E函数打桩，并且已经定义好了其桩函数Test_Func_1_Stub_Func_E，因为Func_E是在YYY.c文件中被Func_D调用，所以其正式的桩函数定义在Test_YYY.c文件中：
#ifdef YYY_C

uint8 Stub_Func_E()
{
   ///此处调用跨模块桩函数，如果不是在Test_Func_C_1中执行流程，不会调用此桩函数，对于不同的桩函数类型有不同的4个STUB_CALL宏可调用
  STUB_CALL_REVALUE_NO_ARGS("Test_Func_C_1", Test_Func_1_Stub_Func_E);
}

#endif

四、文件的组织
所有的被测试c文件都有一个对应Test_文件名.c文件，统一放在TEST目录下
打开单元测试功能，需要打开User_Cfg.h中文件中的宏:
#define UNIT_TEST_EN                   1 ///<单元测试开关
写好测试文件后，按如下方式加入unit_tests.h中：
#if UNIT_TEST_EN
#include "Test_XXX.c"
#include "Test_YYY.c"
...
#endif

在All_Unit_Tests.c中调用每个c文件的总的测试函数
void Tests_All(void)
{
  Test_XXX();
  Test_YYY();
  ....

}
每次修改程序后，都运行一次All_Tests，确保所有的测试代码都通过
*/

#ifdef UNIT_TEST_EN

///以下是4个跨模块打桩的函数宏，该调用插入到真正桩函数的第一行执行
///调用无返回值，无入口参数的桩
#define STUB_CALL_VOID_NO_ARGS(_Test_Name, Func_Name) do{\
                                                           if(Chk_Test_Name(_Test_Name))\
                                                             {  Func_Name(); return;}\
                                                           }while(0)
                                                             
///调用有返回值，无入口参数的桩                                                             
#define STUB_CALL_REVALUE_NO_ARGS(_Test_Name, Func_Name) do{\
                                                           if(Chk_Test_Name(_Test_Name))\
                                                             {  return Func_Name(); }\
                                                           }while(0)
///调用无返回值，有入口参数的桩 
#define STUB_CALL_VOID_ARGS(_Test_Name, Func_Name, ...) do{\
                                                           if(Chk_Test_Name(_Test_Name))\
                                                             {  Func_Name(__VA_ARGS__); return;}\
                                                           }while(0)
                                                             
///调用有返回值，有入口参数的桩                                                             
#define STUB_CALL_REVALUE_ARGS(_Test_Name, Func_Name, ...) do{\
                                                           if(Chk_Test_Name(_Test_Name))\
                                                             {  return Func_Name(__VA_ARGS__); }\
                                                           }while(0)


#define STUB0(x)     Chk_Stub_Func(#x) > 0?Stub_##x():x()  ///<无形参型函数的打桩宏，当前调用函数就是测试的函数吗？如果是则调用桩函数，否则调用原函数
#define STUB1(x,...) Chk_Stub_Func(#x) > 0?Stub_##x(__VA_ARGS__):x(__VA_ARGS__)  ///<有形参函数的打桩宏



//------------V1.0增加接口，简化调用，同时建议每个函数只搞一个桩函数，该桩函数内再分支，减少测试对源代码的侵入性------------------
//可以完全只用这4个宏，不再用STUB0和STUB1
#define STUB_VOID_NO_ARGS(Func_Name)                       do{\
                                                             if(Chk_Stub_Func(TO_STR(Func_Name)))\
                                                             {  Func_Name(); return;}\
                                                           }while(0)
                                                             
///调用有返回值，无入口参数的桩                                                             
#define STUB_REVALUE_NO_ARGS(Func_Name)                    do{\
                                                             if(Chk_Stub_Func(TO_STR(Func_Name)))\
                                                             {  return Func_Name(); }\
                                                           }while(0)
///调用无返回值，有入口参数的桩 
#define STUB_VOID_ARGS(Func_Name, ...)                     do{\
                                                             if(Chk_Stub_Func(TO_STR(Func_Name)))\
                                                             {  Func_Name(__VA_ARGS__); return;}\
                                                           }while(0)
                                                             
///调用有返回值，有入口参数的桩                                                             
#define STUB_REVALUE_ARGS(Func_Name, ...)                  do{\
                                                             if(Chk_Stub_Func(TO_STR(Func_Name)))\
                                                             {  return Func_Name(__VA_ARGS__); }\
                                                           }while(0) 
//用于流程测试的变量                                                             
typedef struct
{
  uint8 Head;
  
  uint8 Init_Flag;         //第一次进入初始化标志
  
  uint8 Entry_Flag;        //主测试函数就绪标志
  uint8 Buddy_Entry_Flag;  //测试伙伴函数就绪标志
  
  uint32 Ms_Timer;         //用于记录进入测试流程时的当时毫秒值
  uint32 Buddy_Ms_Timer;   //用于记录进入伙伴测试流程时的当时毫秒值
  
  uint32 Test_Ms_Counts;   //测试时长，ms
  
  uint8 Tail;  
  
}S_Test_Flow_Info;

typedef void (*T_pTest_Func)();

#define TEST_ASSERT(x)           Test_Assert((x), __FILE__, __FUNCTION__, __LINE__)
#define TEST_CASE(Name)          Test_Case(TO_STR(Name), Test_##Name)
#define TEST_FLOW(Name)          Test_Flow(TO_STR(Name), Test_##Name##_Init, Test_##Name, Test_##Name##_Exit, &Test_##Name##_Info, TEST_##Name##_TIME)
#define TEST_FLOW_BUDDY(Name)    Test_Flow_Buddy(Test_##Name##_Buddy, &Test_##Name##_Info)

#define TEST_CASE_TIMER_INIT()        uint32 Start_Ms_Timer = MS_TIMER;
#define TEST_CASE_TIMEOUT_CHECK(Ms)    (MS_TIMER >= Start_Ms_Timer + Ms)

EXT void Init_Test_Info(void);
EXT void Print_Test_Result(void);
EXT void Start_Test(const char *pTest_Name);
EXT uint8 Chk_Test_Info(void);
EXT uint8 Chk_Stub_Func(const char * pFunc_Name);
EXT uint8 Chk_Test_Name(const char * pTest_Name);
EXT char *Get_Test_Name(void);
EXT uint8 Stub_Add(const char * pFunc_Name);
EXT void Test_Assert(uint8 Condition,const char File[],const char Func[], uint16 Line);
EXT void Test_Case(const char Test_Case_Name[], T_pTest_Func pTest_Func);
EXT void Test_Flow(const char Test_Flow_Name[], T_pTest_Func pTest_Func_Init, T_pTest_Func pTest_Func, T_pTest_Func pTest_Func_Exit, S_Test_Flow_Info *pTest_Flow_Info, uint16 Test_Ms_Counts);
EXT void Test_Flow_Buddy(T_pTest_Func pBuddy_Test_Func, S_Test_Flow_Info *pTest_Flow_Info);
#else
#define STUB_CALL_VOID_NO_ARGS(...)
#define STUB_CALL_REVALUE_NO_ARGS(...)
#define STUB_CALL_VOID_ARGS(...)
#define STUB_CALL_REVALUE_ARGS(...)

#define STUB0(x)     x()
#define STUB1(x,...) x(__VA_ARGS__)

#define STUB_VOID_NO_ARGS(...)
#define STUB_REVALUE_NO_ARGS(...)
#define STUB_VOID_ARGS(...)
#define STUB_REVALUE_ARGS(...)
#endif

#endif

