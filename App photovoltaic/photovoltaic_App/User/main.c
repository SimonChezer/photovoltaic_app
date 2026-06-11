/** 
  * @brief  示例 APP MIAN文件
  * @author 
  * @date   2024-01-18 
  * @version  001 
  * @copyright 
  */

/* Includes ------------------------------------------------------------------*/

#include "main.h"


#define MODULE_TASK_WAIT_MS  ((Os_Ums_t)200)


/* TASK_PVSTART APP起始任务 配置
 * 包括: 任务优先级 堆栈大小 任务函数体
 */
Os_Task_t PVStartHandle;                                        ///< 任务句柄
#define TASK_PVSTART_STK_DEPTH  (16*1024)                               ///< 任务堆栈大小
void Task_PVStart_Func( void * pvParameters );                      ///< 函数体申明
DEF_ONE_TASK(Task_PVStart,Task_PVStart_Func,TASK_PVSTART_STK_DEPTH,INOS_MIN_PRIO,0);
                                                                  ///< Task_PVStart：任务名称
                                                                  ///< Task_PVStart_Func：任务的函数体 指针
                                                                  ///< 0x400：任务栈深度







uint8 Pool[16*1024];                                            ///< 动态内存池
Os_MutexSem_t PoolMutex = INOS_HANDLE_ERR;                      ///< 动态内存互斥量



///APP处理系统通知的事件
void App_Event_Proc(Os_Ueventbits_t ulEventBits)
{
  Inos_Print("APP事件回调处理，用户自己处理事件......"); 
  
  ///掉电事件处理
  if(ulEventBits&INOS_EVENT_PD)
  {
    Inos_Print("掉电事件处理");
  }
  
  ///复位事件处理
  if(ulEventBits&INOS_EVENT_RST)
  {
    Inos_Print("复位事件处理");
  }
  
  ///APP自杀事件处理
  if(ulEventBits&INOS_EVENT_KILL) 
  {
    Inos_Print("APP自杀事件处理");
  }
  
  return ;
}

int main(void *pvParameters)
{
  ( void ) pvParameters;
  Inos_Print("Test_App：测试APP启动，MAIN函数已进入");

  PoolMutex = Inos_Task_MutexSem_Create();
  Inos_Mem_Init(Pool, sizeof(Pool), PoolMutex);
    
  PVStartHandle = CREATE_ONE_TASK(Task_PVStart);
  
  return 0;  
  
}


/** 
  * @brief APP起始任务
  * @param[in] 
  * @param[out] 
  * @return
  * @note 
  * @see
  * @par
  * @code
  * @endcode 
  */
void Task_PVStart_Func(void *pvParameters)
{
  ( void ) pvParameters;
  const char* pTaskName = "\0";
  Os_Task_t TaskNorth = 0;
  Os_Task_t TaskPV = 0;
  Os_Task_t TaskSouth = 0;
  
  Inos_Print("PV_App：Task_PVStart APP起始任务运行成功");
  
  //创建北向通信任务
  TaskNorth = init_Task_NCommu();
  Inos_Print("PV_App：创建北向通信任务 %X",TaskNorth);
  
  //创建光伏功能任务
  TaskPV = init_Task_Photovoltaic();
  Inos_Print("PV_App：创建光伏功能任务 %X",TaskPV);
  
  //创建南向设备管理任务
  TaskSouth = init_Task_SDevice();
  Inos_Print("PV_App：创建南向设备管理任务 %X",TaskSouth);
  
  while(1)
  {
    Inos_Task_DelayMs(1000);
        
    //打印任务运行信息
    pTaskName = Inos_Task_Name_Get();
    Inos_Print("PV_App：Task_PVStart 运行中........^_^........pTaskName：%s", pTaskName); 
    
    Inos_Comp_TaskWdt_Reset();
    Inos_App_Event_Proc(&App_Event_Proc); ///<APP事件处理，每个task都要在任务循环中调用，App_Event_Proc由用户APP自己实现对EventBits的处理
  }
  
}












