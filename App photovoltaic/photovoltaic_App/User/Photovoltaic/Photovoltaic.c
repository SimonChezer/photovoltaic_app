#include "main.h"
#include "Photovoltaic.h"


/* Task_Photovoltaic 光伏功能任务 配置
 * 包括: 任务优先级 堆栈大小 任务函数体
 */
Os_Task_t PhotovoltaicHandle;                                        ///任务句柄
#define TASK_PHOTOVOLTAIC_STK_DEPTH  (2*1024)                               ///< 任务堆栈大小
void Task_Photovoltaic_Func( void * pvParameters );                      ///< 函数体申明
DEF_ONE_TASK(Task_Photovoltaic,Task_Photovoltaic_Func,TASK_PHOTOVOLTAIC_STK_DEPTH,INOS_MIN_PRIO,0);   
                                                                ///< Task_Photovoltaic：任务名称
                                                                ///< Task_Photovoltaic_Func：任务的函数体 指针
                                                                ///< 0x400：任务栈深度

Os_Task_t init_Task_Photovoltaic(void)
{
    PhotovoltaicHandle = CREATE_ONE_TASK(Task_Photovoltaic);
    return PhotovoltaicHandle;
}


/** 
  * @brief 光伏功能任务
  * @param[in] 
  * @param[out] 
  * @return
  * @note
  * @see
  * @par
  * @code
  * @endcode 
  */
void Task_Photovoltaic_Func(void *pvParameters)
{
  ( void ) pvParameters;
  const char* pTaskName = "\0";
  
  while(1)
  {
    Inos_Task_DelayMs(1000);
    //打印任务运行信息
    pTaskName = Inos_Task_Name_Get();
    Inos_Print("PV_App：Task_Photovoltaic 运行中........^_^........pTaskName：%s", pTaskName); 
    
    Inos_Comp_TaskWdt_Reset();
    Inos_App_Event_Proc(&App_Event_Proc); ///<APP事件处理，每个task都要在任务循环中调用，App_Event_Proc由用户APP自己实现对EventBits的处理
  }
  
}