#define TEST_APP_MESSAGE_C


#include "Inos_Api.h"
#include "Pub_Test.h"
#include "Test_App_Message.h"
#include "DLT645.h"
#include "main.h"




#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Debug_Buf_Print
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif



extern const App_Info_t App_Info; 

extern uint8 Spi_Meter_Para_flag;
extern S_Spi_Meter_Para Spi_Meter_Para;

typedef struct
{
  uint8 *pucRecBuf;
  uint8 *pucSendBuf;
}S_App_Message_Pool;
static S_App_Message_Pool AppMessagePool = {(void *)0,(void *)0};


/** 
  * @brief 645接收数据帧的处理，对应答包的解析处理
  * @param[in]
  * @param[out]
  * @retval 
  * @note
  * @see
  * @par
  * @code
  * @endcode 
  */
uint16 Rcv_DLT645_Data_Proc(uint8* pFrame, uint8 FrameLen,uint8* pDst, uint8* pDst_Start, uint16 DstLen, uint16 SrcId)
{
  uint32 PDI;
  uint8 Ctrl_Code, SrcLen; 
  uint8* pSrc; 
  uint16 datalen = 0;
  uint8 i;
  uint32 MeterEnergyComb;

  
  //帧格式检查
  if(Check_Frame_Format(pFrame, FrameLen) == 0)
  {
    return 0;
  } 
  
  //应答的控制码
  Ctrl_Code = *(pFrame + 8);
  
  
  pSrc = pFrame + 10; //数据域起始地址
  SrcLen = FrameLen - 12; //数据域长度
  
  //数据域减33
  
  Sub_33(pSrc, SrcLen);
  
  switch(Ctrl_Code)
  {
  case C_READ_DATA_RES_91: ///<读数据
    memcpy(&PDI, pSrc, sizeof(PDI)); 
    if(PDI == 0x00000000)       ///< 组合有功总
    {
      memcpy(pDst, pSrc+4, 4);
      memcpy(&MeterEnergyComb, pSrc+4, 4);
      datalen = 4;
      Inos_Print("成功抄到基表组合有功电能：%x.%xKWh",MeterEnergyComb/0x100, MeterEnergyComb%0x100);
    }
    if(PDI == 0x04906002)
    {
      memcpy(pDst, pSrc+4, 4);
      memcpy(&Spi_Meter_Para.Point, pSrc+4, 2);
      memcpy(&Spi_Meter_Para.MeterType, pSrc+6, 1);
      memcpy(&Spi_Meter_Para.MeterDataLen, pSrc+7, 1);
      
      memcpy(&Spi_Meter_Para.Decimals, pSrc+8, 1);
      if(Spi_Meter_Para.MeterType == 1)
      {
        memcpy(&Spi_Meter_Para.VC[0], pSrc+9, 4);
        memcpy(&Spi_Meter_Para.CC[0], pSrc+13, 4);
        memcpy(&Spi_Meter_Para.PC[0], pSrc+17, 4);
        memcpy(&Spi_Meter_Para.ZC, pSrc+45, 4);
        
        memcpy(&Spi_Meter_Para.Mode, pSrc+49, 1);
        datalen = 21;
      }
      else
      {
        for(i = 0; i < 3; i++)
        {
          memcpy(&Spi_Meter_Para.VC[i], pSrc+9+(i*12), 4);
          memcpy(&Spi_Meter_Para.CC[i], pSrc+13+(i*12), 4);
          memcpy(&Spi_Meter_Para.PC[i], pSrc+17+(i*12), 4);
        }
        memcpy(&Spi_Meter_Para.ZC, pSrc+45, 4);
        
        memcpy(&Spi_Meter_Para.Mode, pSrc+49, 1);
        datalen = 45;
      }
      Spi_Meter_Para_flag = 1;
      Inos_Print("Spi_Meter_Para---> Point:%d,MeterType:%d,MeterDataLen:%d,Decimals:0x%x,VC[0]:0x%x,VC[1]:0x%x,VC[2]:0x%x,CC[0]:0x%x,CC[1]:0x%x,CC[2]:0x%x ,PC[0]:0x%x,PC[1]:0x%x,PC[2]:0x%x,ZC[0]:0x%x,Mode:%d",\
                 Spi_Meter_Para.Point,Spi_Meter_Para.MeterType,Spi_Meter_Para.MeterDataLen,Spi_Meter_Para.Decimals,\
                  Spi_Meter_Para.VC[0],Spi_Meter_Para.VC[1],Spi_Meter_Para.VC[2],Spi_Meter_Para.CC[0],Spi_Meter_Para.CC[1],Spi_Meter_Para.CC[2], \
                  Spi_Meter_Para.PC[0],Spi_Meter_Para.PC[1],Spi_Meter_Para.PC[2],Spi_Meter_Para.ZC,Spi_Meter_Para.Mode );
    }
    break; 
  case C_READ_DATA_RES_D1:
    datalen = 0;
    break; 
  case C_READ_FOLLOW_DATA:///<读后续数据
    break; 
  case C_SET_DATA_RES_94: ///<写数据,这里要依据请求的标识来判断，只能在外部处理了。
    break;
  case C_SET_DATA_RES_D4: ///<写数据失败
    break;
  case C_FREEZE_DATA: ///<冻结
    break;
  case C_ADJUST_TIME: ///<广播校时
    break;
  case C_SET_ADDR: ///<写表地址
    break;
  case C_READ_ADDR:///<读通信地址
    break;
  case C_SET_COM_BAUD://设通信速度
    break; 
  case C_SET_PSW://修改密码     
    break; 
  case C_CLR_ALL://电表清0
    break; 
  case C_CLR_DEMAND://需量清0
    break; 
  case C_CLR_EVENT://清事件
    break; 
  case C_CTRL: //控制
    break;
  case C_PORT: //多功能端子
    break;
  case C_REMOTE_AUTH: //远程认证
    break;
  case C_REMOTE_AUTH_RES_83: //计算模块认证正常应答
    break;
  case C_REMOTE_AUTH_RES_C3: //计算模块认证异常应答
    break;
  case C_READ_DATA: //读数据
    break;
  default:
    datalen = 0;
    break;
  }
  return datalen;
}

/** 
  * @brief APP层消息测试用例
  * @param[in] 
  * @param[out] 
  * @retval 
  * @note
  * @see
  * @par
  * @code
  *
  * @endcode 
  */
void Test_Api_App_Message(void)
{
  static uint64  TempTickCount = 0, TickCount = 0, SendTickCount = 0, PushTickCount = 0;
  uint8 CtrlCode = 0x11;
  uint16 FrameLen = 0, Foffset;
  uint8 Data[10] = {0x00,0x00,0x00,0x00}, Addr[6]={0xAA,0xAA,0xAA,0xAA,0xAA,0xAA}, Buf[64];
  uint8 MeterData[4] = {0x02,0x60,0x90,0x04};
  int16 RecvLen; 
  uint16 SendLen, Offset,Datalen;
  uint16 SrcId,DstId;
  int16 Result;
  
  
  TEST_CASE_TIMER_INIT(); 
  AppMessagePool.pucRecBuf = Inos_Mem_Alloc(TEST_APP_MESSAGE_BUF_SIZE);  //申请读动态内存，开发者可以选择用全局缓冲区
  AppMessagePool.pucSendBuf = Inos_Mem_Alloc(TEST_APP_MESSAGE_BUF_SIZE); //申请写动态内存，开发者可以选择用全局缓冲区
  TEST_ASSERT(AppMessagePool.pucRecBuf != (void *)0);
  TEST_ASSERT(AppMessagePool.pucSendBuf != (void *)0);

  PushTickCount = Inos_MsCount_Get();
  while(1)
  {
    if(TEST_CASE_TIMEOUT_CHECK(TEST_App_Message_TIME)) 
    {
      break;
    }
    Inos_Task_DelayMs(500);

    TempTickCount = Inos_MsCount_Get();
    if(TempTickCount - TickCount > TEST_METER_COM_TIME)
    {
      TickCount = TempTickCount;

      SrcId = APP_TYPE;                              //源ID是本APP
      DstId = INOS_CH_SPIMETER_ID;                  //目标ID是基表uart通道ID

      Offset = 0;
      //memcpy((uint8*)&MessageSendBuf[Offset], (uint8*)&SrcId, sizeof(SrcId));
      Offset = Offset + sizeof(SrcId);
      memcpy(&AppMessagePool.pucSendBuf[Offset], (uint8*)&DstId, sizeof(DstId));
      Offset = Offset + sizeof(DstId);
      memset(&AppMessagePool.pucSendBuf[Offset], 0xFE, 4);
      Offset = Offset + 4;

      //打包读电量请求包
      FrameLen = DLT645_Data_Pack(Addr, CtrlCode, (uint8*)Data, 4, &AppMessagePool.pucSendBuf[Offset], (uint8*)AppMessagePool.pucSendBuf, TEST_APP_MESSAGE_BUF_SIZE);
      if(FrameLen > 10)
      {
        SendLen = FrameLen + Offset;
        Inos_Print("Test_App：发送抄读基表电量，发送数据如下");
        Inos_Print_Hex((uint8*)AppMessagePool.pucSendBuf, SendLen,32);
        Result = Inos_App_Message_Send((void *)AppMessagePool.pucSendBuf, SendLen, 0);
        if(Result !=  SendLen)
        {
          Inos_Print("Test_App：发送抄读基表电量，写入消息队列失败");
          TEST_ASSERT(0);
        }
        else
        {
          Inos_Print("Test_App：发送抄读基表电量，写入消息队列成功");
          SendTickCount = Inos_MsCount_Get();
        }
      }
      else
      {
        TEST_ASSERT(0);
      }
      
    }

    memset(AppMessagePool.pucRecBuf, 0x00,TEST_APP_MESSAGE_BUF_SIZE);
    RecvLen = 0;
    RecvLen = Inos_App_Message_Rec(AppMessagePool.pucRecBuf, TEST_APP_MESSAGE_BUF_SIZE, 0);   ///< 接收通道、其它APP发送过来的数据
    if(RecvLen > 0)
    {
      SendTickCount = 0;
      if(RecvLen > App_Info.EmergMsgQueueSize*256)
      {
        TEST_ASSERT(0);
      }
      
      memcpy((uint8*)&SrcId, AppMessagePool.pucRecBuf, sizeof(SrcId));                    ///< 提取发送源和目标ID
      memcpy((uint8*)&DstId, AppMessagePool.pucRecBuf+2, sizeof(DstId));
      if(DstId == APP_TYPE)                 ///< 如果收到的目标ID是本APP，解析数据
      {
        /* 在此做数据解析处理 */
        Foffset = FrameLen = Offset = 0;
        FrameLen = Search_Protocol_Frame(((uint8_t *)AppMessagePool.pucRecBuf + Foffset), RecvLen, &Offset);
        if(FrameLen > 0)
        {
          Inos_Print("从接收数据区搜索到1条数据帧，帧长度(%d)，帧起始偏移(%d)", FrameLen, Foffset + Offset);
          Inos_Print_Hex(((uint8_t *)AppMessagePool.pucRecBuf + Foffset + Offset), FrameLen,32);
          
          Datalen = Rcv_DLT645_Data_Proc((uint8_t *)AppMessagePool.pucRecBuf+Offset, FrameLen, (uint8_t *)Buf, (uint8_t *)Buf, sizeof(Buf),SrcId);
          if(Datalen == 0)
          {
            TEST_ASSERT(0);
          }
        }
        else
        {
          TEST_ASSERT(0);
        }
      }
      else
      {
        TEST_ASSERT(0);
      }
    }
    else
    {
      if(SendTickCount > 0)                       ///< 有发送数据，判断是否接收超时
      {
        TempTickCount = Inos_MsCount_Get();
        if((TempTickCount - SendTickCount) > TEST_METER_COM_TIMEOUT)
        {
          TEST_ASSERT(0);
          SendTickCount = 0;
        }
      }
    }
    
    if(Spi_Meter_Para_flag == 0)
    {
      SrcId = APP_TYPE;                              //源ID是本APP
      DstId = INOS_CH_SPIMETER_ID;                  //目标ID是基表uart通道ID

      Offset = 0;
      //memcpy((uint8*)&MessageSendBuf[Offset], (uint8*)&SrcId, sizeof(SrcId));
      Offset = Offset + sizeof(SrcId);
      memcpy(&AppMessagePool.pucSendBuf[Offset], (uint8*)&DstId, sizeof(DstId));
      Offset = Offset + sizeof(DstId);
//      memset(&AppMessagePool.pucSendBuf[Offset], 0xFE, 4);
//      Offset = Offset + 4;
      
      
      FrameLen =  DLT645_Data_Pack(Addr, CtrlCode, (uint8*)MeterData, 4, &AppMessagePool.pucSendBuf[Offset], (uint8*)AppMessagePool.pucSendBuf, TEST_APP_MESSAGE_BUF_SIZE);
      if(FrameLen > 10)
      {
        SendLen = FrameLen + Offset;
        Inos_Print("Test_App：发送抄读计量参数，发送数据如下");
        Inos_Print_Hex((uint8*)AppMessagePool.pucSendBuf, SendLen,32);
        Result = Inos_App_Message_Send((void *)AppMessagePool.pucSendBuf, SendLen, 0);
        if(Result !=  SendLen)
        {
          Inos_Print("Test_App：发送抄读基表计量参数，写入消息队列失败");
          TEST_ASSERT(0);
        }
        else
        {
          Inos_Print("Test_App：发送抄读基表计量参数，写入消息队列成功");
          SendTickCount = Inos_MsCount_Get();
        }
      }
      else
      {
        TEST_ASSERT(0);
      }
    }

    memset(AppMessagePool.pucRecBuf, 0x00,TEST_APP_MESSAGE_BUF_SIZE);
    RecvLen = Inos_App_Message_Push_Rec(AppMessagePool.pucRecBuf, TEST_APP_MESSAGE_BUF_SIZE, 0);    ///< 接收推送消息队列数据
    if(RecvLen > 0)
    {
      Inos_Print("成功读取到推送消息队列数据，RecvLen：%d",RecvLen);
      PushTickCount = Inos_MsCount_Get();
      Inos_Print_Hex(AppMessagePool.pucRecBuf, RecvLen, 32);
      if(RecvLen > App_Info.PushMsgQueueSize*256)
      {
        TEST_ASSERT(0);
      }
    }
    else
    {
      TempTickCount = Inos_MsCount_Get();
      if((TempTickCount - PushTickCount) > TEST_METER_PUSH_REC)
      {
        TEST_ASSERT(0);
        PushTickCount = TempTickCount;
      }
    }
    
  }

  Result = Inos_Mem_Free(AppMessagePool.pucRecBuf);
  if(Result != 0)
  {
    TEST_ASSERT(0);
    Inos_Print("Test_App：动态内存释放失败，Result：",Result);
  }
  Result = Inos_Mem_Free(AppMessagePool.pucSendBuf); 
  if(Result != 0)
  {
    TEST_ASSERT(0);
    Inos_Print("Test_App：动态内存释放失败，Result：",Result);
  }
}







#undef TEST_APP_MESSAGE_C

