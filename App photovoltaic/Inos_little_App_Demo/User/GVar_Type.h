/*
 *  此头文件仅用作S_Global_Var结构体声明，不做他用
 *  S_Global_Var名称不做更改
 *
*/
#ifndef __GVAR_TYPE_H__
#define __GVAR_TYPE_H__

#include "Inos_Api.h"

#define TEST_BUF_SIZE         (1020)

#define MSG_SEND_BUF_SIZE     (512)
#define MSG_REC_BUF_SIZE      (512)


typedef struct
{
  uint16 Data1;
  uint16 Data2;
  uint8  Data3;  
}S_xStruct;

typedef struct
{
//  S_Send_Message_Timer SendMessageTimer;
//  S_Send_Message_Timer EsamSendMessageTimer;
  
  uint64 HeartTimer;
  uint16 Data1;
  uint8 Buf[TEST_BUF_SIZE];
  uint16 Data2;
  S_xStruct S_Struct1;
  
  uint64 SendTimer;
  uint8 SendBuf[MSG_SEND_BUF_SIZE];
  uint8 RecBuf[MSG_REC_BUF_SIZE];
  
  uint8 RecCANBuf[16];
  uint8 SendCANBuf[16];
  
  
}S_Global_Var; 


#endif //__GVAR_TYPE_H__