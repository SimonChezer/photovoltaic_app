/*
 * 
 *
 * @brief      App Api Functions declare
 * @author     Puck
 * @date       2024-01-18
 * @version    v001
 * @copyright  Inos Group
 * 
 * 
 *
 */

#ifndef __INOS_KERNEL_API_H__
#define __INOS_KERNEL_API_H__




#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef EXT
#ifdef  INOS_KERNEL_API_C
#define EXT
#else
#define EXT extern
#endif


EXT uint64              Inos_MsCount_Get(void);
EXT int8                Inos_Rtc_Read(uint8 *const pucReadBuf,uint8 usReadBufLenBytes); 

#ifndef LAPP_MOUDLE
EXT void                Inos_App_Init(void);
EXT void                Inos_App_Trap(uint32 ulFlag,uint32 ulR9);

EXT uint16              Inos_App_Run_Num_Get(void);


EXT Os_Task_t           Inos_Task_Create(const Inos_Task_t * const pxTask);
EXT Os_Ubool_t          Inos_Task_Delete(Os_Task_t xHandle);
EXT Os_Ubool_t          Inos_Task_Block_Time_Set(Os_Task_t Handle,uint32 ulMaxSchedMs);
EXT void                Inos_Task_DelayMs(Os_Ums_t xMsToDelay);
EXT const char          *Inos_Task_Name_Get(void);

EXT Os_MutexSem_t       Inos_Task_MutexSem_Create(void);
EXT Os_Ubool_t          Inos_Task_MutexSem_Delete(Os_MutexSem_t xMutexSem);
EXT Os_Ubool_t          Inos_Task_MutexSem_Take(Os_MutexSem_t xMutexSem,Os_Ums_t xMsToWait);

EXT Os_Ubool_t          Inos_Task_MutexSem_Give(Os_MutexSem_t xMutexSem);   
EXT Os_Message_t        Inos_Task_Message_Create(uint16 usSize);
EXT Os_Ubool_t          Inos_Task_Message_Delete(Os_Message_t xMessage);
EXT uint16              Inos_Task_Message_Send(Os_Message_t xMessage,\
                                                const void *pvSendBuf,\
                                                uint16 usSendBytes,\
                                                Os_Ums_t xMsToWait);
EXT uint16              Inos_Task_Message_Rec(Os_Message_t xMessage,\
                                               void *pvRecBuf,\
                                               uint16 usRecBufLenBytes,\
                                               Os_Ums_t xMsToWait);
EXT uint16              Inos_Task_Message_Query(Os_Message_t xMessage,\
                                               void *pvRecBuf,\
                                               uint16 usRecBufLenBytes,\
                                               Os_Ums_t xMsToWait);

EXT Os_Event_t          Inos_Task_Event_Create(void);
EXT Os_Ubool_t          Inos_Task_Event_Delete(Os_Event_t xEvent);
EXT Os_Ueventbits_t     Inos_Task_Event_SetBits(Os_Event_t xEvent, Os_Ueventbits_t xBitsToSet);
EXT Os_Ueventbits_t     Inos_Task_Event_ClrBits(Os_Event_t xEvent, Os_Ueventbits_t xBitsToSet);
EXT Os_Ueventbits_t     Inos_Task_Event_Wait_OrBits_Rd(Os_Event_t xEvent,Os_Ueventbits_t xBitsToWaitFor,Os_Ums_t xMsToWait);          
EXT Os_Ueventbits_t     Inos_Task_Event_Wait_OrBits_RdClr(Os_Event_t xEvent,Os_Ueventbits_t xBitsToWaitFor,Os_Ums_t xMsToWait);  
EXT Os_Ueventbits_t     Inos_Task_Event_Wait_AndBits_Rd(Os_Event_t xEvent,Os_Ueventbits_t xBitsToWaitFor,Os_Ums_t xMsToWait);  
EXT Os_Ueventbits_t     Inos_Task_Event_Wait_AndBits_RdClr(Os_Event_t xEvent,Os_Ueventbits_t xBitsToWaitFor,Os_Ums_t xMsToWait);  

EXT uint32_t Inos_Sys_Total_Heap_Bytes_Get(void);
EXT uint32_t Inos_Sys_Min_Free_Heap_Bytes_Get(void);
EXT uint32_t Inos_Sys_Free_Heap_Bytes_Get(void);

EXT uint32_t Inos_App_Total_Heap_Bytes_Get(Os_Uapp_t xAppType);
EXT uint32_t Inos_App_Free_Heap_Bytes_Get(Os_Uapp_t xAppType);

EXT uint32_t Inos_Task_Total_Stack_Bytes_Get(Os_Task_t lTaskId);
EXT uint32_t Inos_Task_Free_Stack_Bytes_Get(Os_Task_t lTaskId);

EXT uint8_t Inos_App_Heap_Bytes_Cal(Os_Uapp_t xAppType,uint32_t *ulSysUseBytes,uint32_t *ulAppUseBytes);
EXT uint32_t Inos_Task_Heap_Bytes_Cal(void);
EXT uint32_t Inos_Mutex_Heap_Bytes_Cal(void);
EXT uint32_t Inos_Event_Heap_Bytes_Cal(void);
EXT uint32_t Inos_Message_Heap_Bytes_Cal(uint32_t MessageBytes);

#endif /* LAPP_MOUDLE */

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif


