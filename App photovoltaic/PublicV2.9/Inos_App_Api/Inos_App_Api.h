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


#ifndef __INOS_APP_API_H__
#define __INOS_APP_API_H__




#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef EXT
#ifdef  INOS_APP_API_C
#define EXT
#else
#define EXT extern
#endif

#define MAX_APP_NUM  20///<最大支持APP个数
#define CH_ID_TYPE                Os_Uch_t
typedef struct
{
  
  uint16 Src_Type;  ///<数据来源ID
  uint16 Dst_Type;  ///<数据目标ID
  uint16 Message_len;///<消息长度
  
  uint32 PDI;  ///<协议标识  
  uint8 Addr[6]; ///<6字节表地址
  uint8 Ctrl;    ///<控制码  
  uint8 Direction;///<传送方向  0：主站发出的命令帧，1：从站发出的命令帧

}S_Send_Info_Struct;



///回调函数指针类型定义
typedef void (*App_FeventCallBack_t)(uint32 EventBits);

#define INOS_EVENT_PD    (uint32)(1<<0)  ///<Bit0  置1表示掉电事件发生
#define INOS_EVENT_RST   (uint32)(1<<1)  ///<Bit1  置1表示复位事件发生
#define INOS_EVENT_KILL  (uint32)(1<<2)  ///<Bit2  置1表示通知用户APP自杀,用户APP调用Inos_App_Event_Proc，会自动处理该事件。
#define INOS_EVENT_FAULT (uint32)(1<<3)  ///<Bit3  置1表示第一次App异常事件发生

EXT uint16      Inos_App_FaultBits_Get(Os_Uapp_t *pulFirstFaultAppType);

EXT int16 Inos_App_Message_Push_Private(void *const pvSendBuf, uint16 usSendBytes,Os_Ums_t xMsToWait);
EXT int16       Inos_App_Message_Rec(void *const pvRecBuf, uint16 usRecBufLenBytes, Os_Ums_t xMsToWait);
EXT int16       Inos_App_Message_Send(void *const pvSendBuf, uint16 usSendBytes,Os_Ums_t xMsToWait);
EXT int16       Inos_App_Message_Push_Rec(void *const pvRecBuf, uint16 usRecBufLenBytes,Os_Ums_t xMsToWait);

//EXT Os_Task_t   Inos_Task_Handle_Get(Os_Uapp_t *pucApptype);

#ifndef LAPP_MOUDLE
EXT Os_Ueventbits_t     Inos_App_Events_Notify(Os_Uapp_t xAppType,Os_Ueventbits_t ulEeventBits);
EXT Os_Ubool_t          Inos_App_Events_NotifyBroadCast(Os_Ueventbits_t ulEeventBits);
EXT Os_Ueventbits_t     Inos_App_EventsOr_Wait(Os_Uapp_t xAppType,Os_Ueventbits_t ulEventBits,Os_Ums_t xMsToWait);
EXT Os_Ueventbits_t     Inos_App_EventsAnd_Wait(Os_Uapp_t xAppType,Os_Ueventbits_t ulEventBits,Os_Ums_t xMsToWait);

EXT Os_Ubool_t          Inos_App_Events_Clear(Os_Ueventbits_t ulEventBits);
EXT int8               Inos_App_Event_Proc(App_FeventCallBack_t pfCallBack);
#endif /* LAPP_MOUDLE */

EXT uint16 Check_Logicaddr_With_Apptype(uint16 APP_Type);
EXT uint16 Check_Apptype_With_Logicaddr(uint8 Logic_Addr,uint8 Extend_Addr);
EXT int16 Inos_Meter_Sync_Meter_Data_Read(uint8 BlockIndex,uint8 *pDst,uint16 DstSize);
EXT int16 Inos_Comp_Meter_SyncData_Read(uint8 ucBlockIndex,uint8 *pucDst,uint16 usDstSize);
EXT const char* FindAppNameByType(uint16 AppType); 
EXT uint16 FindAppTypeByName(const char* AppName); 
EXT uint8 Inos_ChipUID_Get(uint8 *const pucReadBuf, uint8 usReadBufLenBytes);


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif


