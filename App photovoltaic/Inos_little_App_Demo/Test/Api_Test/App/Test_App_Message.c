#define TEST_APP_MESSAGE_C

#include "main.h"

#include "Test_App_Message.h"




#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Debug_Buf_Print
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif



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
  memcpy(&PDI, pSrc, sizeof(PDI)); 
  
  switch(Ctrl_Code)
  {
  case C_READ_DATA_RES_91: ///<读数据
    if(PDI == 0x00000000)       ///< 组合有功总
    {
      memcpy(pDst, pSrc+4, 4);
      memcpy(&MeterEnergyComb, pSrc+4, 4);
      datalen = 4;
      Inos_Print("成功抄到基表组合有功电能：%x.%xKWh",MeterEnergyComb/0x100, MeterEnergyComb%0x100);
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
    memcpy(pDst, &PDI, sizeof(PDI)); 
    break;
  default:
    datalen = 0;
    break;
  }
  return datalen;
}



/** 
  * @brief 抄读基表电量数据
  * @param[in]
  * @param[out]
  * @retval 
  * @note
  * @see
  * @par
  * @code
  * @endcode 
  */
void Test_Demo_Meter_Energy(void)
{
  uint16 SendLen, Offset;
  uint16 Result;
  uint8 Addr[6]={0xAA,0xAA,0xAA,0xAA,0xAA,0xAA};
  uint8 CtrlCode = 0x11;
  uint16 FrameLen=0;
  uint8 Data[10]= {0x00,0x00,0x00,0x00};
  uint16 SrcLen = 4;
  uint16 SrcId,DstId;

  /// 发送抄读基表电量数据 
  SrcId = APP_TYPE;                               //源ID是本APP
  DstId = INOS_CH_SPIMETER_ID;                    //目标ID是基表SPI通道ID

  Offset = 0;
  memcpy((uint8*)&G.SendBuf[Offset], (uint8*)&SrcId, sizeof(SrcId));
  Offset = Offset + sizeof(SrcId);
  memcpy((uint8*)&G.SendBuf[Offset], (uint8*)&DstId, sizeof(DstId));
  Offset = Offset + sizeof(DstId);
  memset((uint8*)&G.SendBuf[Offset], 0xFE, 4);
  Offset = Offset + 4;

  //打包读电量请求包
  FrameLen = DLT645_Data_Pack(Addr, CtrlCode, (uint8*)Data, SrcLen, (uint8*)&G.SendBuf[Offset], (uint8*)G.SendBuf, sizeof(G.SendBuf));
  if(FrameLen > 10)
  {
    SendLen = FrameLen + Offset;
    Inos_Print("Test_App：发送抄读基表电量，发送数据如下");
    Inos_Print_Hex((uint8*)G.SendBuf, SendLen,32);
    Result = Inos_App_Message_Send((void *)G.SendBuf, SendLen, 0);
    if(Result !=  SendLen)
    {
      Inos_Print("Test_App：发送抄读基表电量，写入消息队列失败");
    }
    else
    {
      Inos_Print("Test_App：发送抄读基表电量，写入消息队列成功");
    }
    memcpy(&SrcId, G.SendBuf, 2);
    if(SrcId != APP_TYPE)
    {
      ASSERT_FAILED();
    }
    
  }
  
  return ;
}


const uint8 TestDataBuf03FA0101[] = {0x68,0x02,0x00,0x00,0x00,0x00,0x00,0x68,0x91,0x0B,0x34,0x34,0x2D,0x36,0x33,0x33,0x33,0x33,0x33,0x33,0x33,0x9E,0x16};
const uint8 TestDataBuf03FA0100[] = {0x68,0x02,0x00,0x00,0x00,0x00,0x00,0x68,0x91,0x08,0x33,0x34,0x2D,0x36,0x33,0x33,0x33,0x33,0x01,0x16};

/** 
  * @brief 接收外部通信处理
  * @param[in]
  * @param[out]
  * @retval 
  * @note
  * @see
  * @par
  * @code
  * @endcode 
  */
void Test_Demo_Commu_Proc(void)
{
  int16 Result;
  uint16 RecvLen, SendLen;
  uint16 SrcId,DstId;
  uint16 FrameLen,F_offset,offset;
  uint8 Buf[64];
  uint32 PDI = 0;
  
  /// 读取本APP接收消息队列数据，做出处理
  RecvLen = Inos_App_Message_Rec(G.RecBuf, sizeof(G.RecBuf), 0);
  if(RecvLen > 0)
  {
    /// 判断数据源ID，目标ID，是否需要处理
    memcpy((uint8*)&SrcId, G.RecBuf,sizeof(SrcId));
    memcpy((uint8*)&DstId, (uint8*)G.RecBuf+2,sizeof(DstId));
    if(DstId != APP_TYPE)                 ///< 如果收到的目标ID是本APP，解析数据
    {
      ASSERT_FAILED();
    }
    else
    {
      /// 收到消息队列数据，解析数据
      F_offset = FrameLen = offset = 0;
      FrameLen = Search_Protocol_Frame(((uint8_t *)G.RecBuf + F_offset), RecvLen, &offset);
      if(FrameLen > 0)
      {
        Inos_Print("从接收数据区搜索到1条数据帧，帧长度(%d)，帧起始偏移(%d)",FrameLen,F_offset+offset);
        Inos_Print_Hex(((uint8_t *)G.RecBuf + F_offset + offset), FrameLen,32);
        
        Rcv_DLT645_Data_Proc((uint8_t *)G.RecBuf+offset, FrameLen, (uint8_t *)Buf, (uint8_t *)Buf, sizeof(Buf),SrcId);
        memcpy(&PDI, Buf, sizeof(PDI));
        DstId = SrcId;
        SrcId = 0;
        offset = 0;
        memcpy((uint8*)&G.SendBuf[offset], (uint8*)&SrcId, sizeof(SrcId));
        offset = offset + sizeof(SrcId);
        memcpy((uint8*)&G.SendBuf[offset], (uint8*)&DstId, sizeof(DstId));
        offset = offset + sizeof(DstId);
        if(PDI == 0x03FA0101)
        {
          memcpy((uint8*)&G.SendBuf[offset], TestDataBuf03FA0101, sizeof(TestDataBuf03FA0101));
          
          SendLen = sizeof(TestDataBuf03FA0101) + offset;
          Inos_Print("Test_App：应答外部抄读数据");
          Inos_Print_Hex((uint8*)G.SendBuf, SendLen,32);
          Result = Inos_App_Message_Send((void *)G.SendBuf, SendLen, 0);
          if(Result !=  SendLen)
          {
            Inos_Print("Test_App：发送消息队列失败，Result:%d",Result);
          }
          memcpy(&SrcId, G.SendBuf, 2);
          if(SrcId != APP_TYPE)
          {
            ASSERT_FAILED();
          }
        }
        else if(PDI == 0x03FA0100)
        {
          memcpy((uint8*)&G.SendBuf[offset], TestDataBuf03FA0100, sizeof(TestDataBuf03FA0100));
          
          SendLen = sizeof(TestDataBuf03FA0100) + offset;
          Inos_Print("Test_App：应答外部抄读数据");
          Inos_Print_Hex((uint8*)G.SendBuf, SendLen,32);
          Result = Inos_App_Message_Send((void *)G.SendBuf, SendLen, 0);
          if(Result !=  SendLen)
          {
            Inos_Print("Test_App：发送消息队列失败，Result:%d",Result);
          }
          memcpy(&SrcId, G.SendBuf, 2);
          if(SrcId != APP_TYPE)
          {
            ASSERT_FAILED();
          }
        }
        
      }
      
    }
  }

  return ;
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
  uint64 Temp_Timer = 0;
  
  /// 发送抄读基表电量帧
  Temp_Timer = Inos_MsCount_Get();
  if(Temp_Timer -  G.SendTimer > 2000)
  {
    G.SendTimer = Temp_Timer;
    Test_Demo_Meter_Energy();
    
  }
  
  /// 接收外部数据处理
  Test_Demo_Commu_Proc();

}







#undef TEST_APP_MESSAGE_C

