/*
 * 
 *
 * @brief      Macro
 * @author     Puck
 * @date       2024-01-18
 * @version    v001
 * @copyright  Inos group
 * 
 * 
 *
 */



#ifndef __INOS_APP_DEFINE_H__
#define __INOS_APP_DEFINE_H__


#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
  
   
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>
#include "Inos_define.h"



#undef EXT
#ifdef INOS_INOS_APP_C
#define EXT
#else
#define EXT extern
#endif

#define INOS_FALSE              ((uint8)0)
#define INOS_TRUE               ((uint8)1)

#define INOS_APPTYPE_NULL       ((uint16)(0xFFFF))

#define INOS_HANDLE_NULL        ((int32)(-2))
#define INOS_HANDLE_ERR         ((int32)(-1))

#define INOS_MIN_PRIO           0
#define INOS_MAX_PRIO           30
#define INOS_PRIO_ERR           0xFFFFFFFF

#define INOS_MAX_DELAY_MS       0xFFFFFFFF


#define INOS_INIT(item, content)  .item=content





typedef uint8             Os_Ubool_t;
typedef uint32            Os_Utick_t;
typedef uint32            Os_Ums_t;
typedef uint32            Os_Ustack_t;

typedef int32             Os_Uprio_t; 
typedef uint16            Os_Ustkdepth_t;  

typedef int32             Os_Handle_t; 
typedef int32             Os_Task_t;
typedef int32             Os_MutexSem_t;
typedef int32             Os_Event_t;
typedef int32             Os_Message_t;
typedef uint32            Os_Ueventbits_t;


typedef uint16            Os_Uapp_t;
typedef uint16            Os_Uch_t;
typedef uint16            Os_Uver_t;

typedef void (* Os_Ftask_t)( void * );


typedef struct
{
  uint32      Head;
  const char    *pcTaskName;
  Os_Ftask_t     pxTaskFunc;    
  Os_Ustack_t    *pxTaskStackBottom;     ///< 栈底
  Os_Ustkdepth_t xTaskStackDepth;        ///< 栈深度(一个深度为4字节) 
  uint8         ucTaskPrio;             ///< 同一个App中,不同任务的优先级: INOS_MIN_PRIO~INOS_MAX_PRIO
  uint8         ucSlicePrio;            ///< 任务时间片优先级:INOS_MIN_SLICE_PRIO~ INOS_MAX_SLICE_PRIO
  uint32      Tail;
  
} Inos_Task_t;  ///< 所有task参数信息


#define _COMPILE_CONNECT_AGAIN(x,y)      x##y
#define _COMPILE_CONNECT(x, y)          _COMPILE_CONNECT_AGAIN(x, y)

#define _COMPILE_ASSERT(express,line) \
typedef char _COMPILE_CONNECT(INOS_COMPILE_ASSERT_ERR_AT_LINE, line)[(express)? 1:-1]

#define INOS_COMPILE_ASSERT(express) _COMPILE_ASSERT(express, __LINE__)      
      
      
#pragma diag_suppress=Pe301

/*  定义一个任务信息块 */
#define DEF_ONE_TASK(TaskName,TaskFunc,StackSize,TaskPrio,SlicePrio)                            \
                INOS_COMPILE_ASSERT ((StackSize >= 32));                                        \
                INOS_COMPILE_ASSERT ((TaskPrio <= INOS_MAX_PRIO));                              \
                INOS_COMPILE_ASSERT ((SlicePrio <= INOS_MAX_PRIO));                             \
                static Os_Ustack_t TaskName##Stack[StackSize/sizeof(Os_Ustack_t)];             \
                static Inos_Task_t  Task##TaskName##Para=                                      \
                {                                                                               \
                  INOS_INIT(Head, 0xa5a5a5a5),                                                  \
                  INOS_INIT(pcTaskName, #TaskName),                                             \
                  INOS_INIT(pxTaskFunc, (Os_Ftask_t)TaskFunc),                                  \
                  INOS_INIT(xTaskStackDepth,StackSize/sizeof(Os_Ustack_t)),                    \
                  INOS_INIT(pxTaskStackBottom, TaskName##Stack),                                \
                  INOS_INIT(ucTaskPrio, TaskPrio),                                              \
                  INOS_INIT(ucSlicePrio,SlicePrio),                                             \
                  INOS_INIT(Tail,0xa5a5a5a5),                                                   \
                } 
                                                
/*  创建一个普通的非静默任务,在创建之前，请使用 DEF_ONE_TASK 定义一个任务，任务名称必须要保持一致*/                                               
#define CREATE_ONE_TASK(TaskName)         Inos_Task_Create(&Task##TaskName##Para)                                                
                                       

                  
extern Os_Ubool_t Inos_Task_Block_Time_Set(Os_Task_t Handle,uint32 ulMaxSchedMs);
extern Os_Task_t  Inos_Task_Create(const Inos_Task_t * const pxTask);
static inline Os_Task_t _Create_Task_With_Block_Time(const Inos_Task_t * const pxTask,uint32 ulMaxSchedMs) \
{                                                                       \
  Os_Task_t Handle=Inos_Task_Create(pxTask);                            \
  if(Inos_Task_Block_Time_Set(Handle,ulMaxSchedMs) == 0)                                     \
    return INOS_HANDLE_ERR;                                             \
  return  Handle;                                                       \
}

/*  创建一个静默任务，在创建之前，请使用 DEF_ONE_TASK 定义一个任务，任务名称必须要保持一致*/
#define CREATE_ONE_SILENT_TASK(TaskName) _Create_Task_With_Block_Time(&Task##TaskName##Para,INOS_MAX_DELAY_MS)



#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif
