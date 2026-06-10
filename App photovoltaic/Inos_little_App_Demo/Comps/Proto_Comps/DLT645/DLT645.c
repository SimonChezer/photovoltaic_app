#define DLT645_C

#include "DLT645.h"
#include <string.h>
#include "Pub.h"





uint8 CHeck_Same_Buf1(uint8 *Src,uint8 *Dst,uint16 Len)
{
  uint16 i;
  
  for(i=0;i<Len;i++)
  {
    if(Src[i]!=Dst[i])
      return 0;    
  }  
  return 1;   
}

uint8 Check_DLT645_Frame_Format(uint8* pFrame, uint16 FrameLen)
{
  uint8 Sum; 

 // TRACE();

  if(!(0x68 == * pFrame && 0x68 == * (pFrame + 7) && 0x16 == * (pFrame + FrameLen - 1)))//判断帧头和帧尾
  {
    return 0;
  } 

  Sum = 0;
  Get_Buf_MulitByte_Sum(pFrame, FrameLen - 2, 1, &Sum, 1); //判断校验和
  if(!(Sum == * (pFrame + FrameLen - 2)))
  {
    return 0;
  }  

  return 1;
}

uint8 Check_DLT645_Frame_Format_Spi(uint8* pFrame, uint16 FrameLen)
{
  uint32 Sum, SumTemp; 

  if(!(0x68 == * pFrame && 0x16 == * (pFrame + FrameLen - 1)))//判断帧头和帧尾
  {
    return 0;
  } 

  Sum = 0;
  Get_Buf_MulitByte_Sum(pFrame+1, FrameLen - 6, 4, (uint8*)&Sum, 4); //判断校验和
  memcpy(&SumTemp, (pFrame + FrameLen - 5), 4);
  if(!(Sum == SumTemp))
  {
    return 0;
  }  

  return 1;
}

uint16 Search_DLT645_Frame(uint8 *pSrc,uint16 SrcLen,uint16 *pOffset)
{
  uint16 i;
  uint16 Len;
  
  if(SrcLen<10)
    return 0;
  
  for(i=0;i<SrcLen-10;i++)
  {
    if(*(pSrc+i) == 0x68 &&*(pSrc+i+7) == 0x68)
    {
      Len=*(pSrc+i+9)+ *(pSrc+i+10)*256;//数据域长度
      Len+=13;//加上帧头尾---------原来是12 ，这个是13是因为 数据域的长度+1了 ，两个字节
      if((i+Len)<=SrcLen && Check_DLT645_Frame_Format(pSrc+i,Len) == 1)//帧格式正确
      {
        *pOffset=i;
        return Len;       
      }
    }
  }
  return 0;
}


uint16 Search_DLT645_Frame_Spi(uint8 *pSrc,uint16 SrcLen,uint16 *pOffset)
{
  uint16 i;
  uint16 Len;
  
  if(SrcLen<10)
    return 0;
  
  for(i=0;i<SrcLen-10;i++)
  {
    if(*(pSrc+i) == 0x68 && (*(pSrc+i+1) == 0x31 || *(pSrc+i+1) == 0x33 || *(pSrc+i+1) == 0x34 || *(pSrc+i+1) == 0x35))
    {
      Len=*(pSrc+i+2)+ *(pSrc+i+3)*256;//数据域长度
      Len+=2;//加上帧头尾
      if((i+Len)<=SrcLen)//帧格式正确
      {
        if(Check_DLT645_Frame_Format_Spi(pSrc+i,Len) == 1)
        {
          *pOffset=i;
          return Len; 
        }
        else
        {
          return 0;
        }
      }
    }
  }
  return 0;
}






//检查645帧格式, pFrame表示帧起始地址, FrameLen表示帧的长度
uint8 Check_Frame_Format(uint8* pFrame, uint8 FrameLen)
{
  uint8 Sum; 


  if(!(0x68 == * pFrame && 0x68 == * (pFrame + 7) && 0x16 == * (pFrame + FrameLen - 1)))//判断帧头和帧尾
  {
    return 0;
  } 

  Sum = 0;
  Get_Buf_MulitByte_Sum(pFrame, FrameLen - 2, 1, &Sum, 1); //判断校验和
  if(!(Sum == * (pFrame + FrameLen - 2)))
  {
    return 0;
  }  

  return 1;
}

//寻找协议帧，在某个pSrc开始的buf中
//寻找一条645帧
//pSrc，搜索的缓冲区起始位置
//SrcLen,缓冲区长度
//pOffset,找到的帧的起始偏移，相对于SrcLen
//返回值:找到的帧长
uint16 Search_Protocol_Frame(uint8 *pSrc,uint16 SrcLen,uint16 *pOffset)
{
  uint16 i;
  uint16 Len;
  
  if(SrcLen<10)
    return 0;
  
  for(i=0;i<SrcLen-10;i++)
  {
    if(*(pSrc+i) == 0x68 &&*(pSrc+i+7) == 0x68)
    {
      Len=*(pSrc+i+9);//数据域长度
      Len+=12;//加上帧头尾
      if((i+Len)<=SrcLen && Check_Frame_Format(pSrc+i,Len) == 1)//帧格式正确
      {
        *pOffset=i;
        return Len;       
      }
    }
  }
  return 0;
}

//减0x33
void Sub_33(uint8 *pSrc, uint8 SrcLen)
{
  uint8 i;
  
  for(i = 0; i < SrcLen; i ++)
    *(pSrc + i) = *(pSrc + i) - 0x33;
}


//数据打包
//Addr，6字节表地址
//Ctrl_Code控制码
//pSrc需要打包的数据域
//SrcLen数据域长度
//pDst目标缓冲区
//pDst_Start和DstLen一起限定pDst和帧长
uint16 DLT645_Data_Pack(uint8 Addr[], uint8 Ctrl_Code, uint8* pSrc, uint16 SrcLen, uint8* pDst, uint8* pDst_Start, uint16 DstLen)
{
  uint8 i;


  if(!(pDst >= pDst_Start && pDst + SrcLen + 15 <= pDst_Start + DstLen))
  {
    return 0;
  }


  *(pDst) = 0x68;
  //if(CH_RS485_1 == Ch || CH_IRAD == Ch)//根据不同通道填充不同的表地址
  memcpy(pDst + 1, Addr, 6);
  //else
  //memcpy(pDst+1,(void *)Meter_Addr.Addr[1],6,pDst_Start,DstLen);

  *(pDst + 7) = 0x68;
  *(pDst + 8) = Ctrl_Code;//控制码
  *(pDst + 9) = (uint8) SrcLen;
  memcpy(pDst + 10, pSrc, SrcLen);
  
  for(i = 0; i < SrcLen; i ++)//数据域+0x33
  {
    *(pDst + 10 + i) += 0x33;
  }
  Get_Buf_MulitByte_Sum(pDst, SrcLen + 10, 1, pDst + 10 + SrcLen, 1);
  *(pDst + SrcLen + 11) = 0x16;
  return SrcLen + 12;
}

//645应答帧与发送帧是否匹配的判断
//pFrame 接收的645帧
//FrameLen 接收的645帧长度
//SrcLen, 帧长
//Send_Addr, 发送帧的表地址
//Send_PDI, 发送帧的数据标识
//Send_Ctrl, 发送帧的控制码
//接收帧与发送帧信息匹配返回1，不匹配返回0
uint8 Check_Rcv_DLT645_Data_Proc(uint8* pFrame, uint8 FrameLen, uint8* Send_Addr, uint32 Send_PDI, uint8 Send_Ctrl)
{
  uint32 PDI;
  uint8 Ctrl_Code,Flag = 1;//SrcLen; 
  uint8* pSrc;
  //uint8 Addr_AA[6]={0xAA,0xAA,0xAA,0xAA,0xAA,0xAA};

  //帧格式检查
  if(Check_Frame_Format(pFrame, FrameLen) == 0)
  {
    return 0;
  } 

  //应答的控制码
  Ctrl_Code = *(pFrame + 8);
  
  //判断表地址是否一致,请求包的表地址不是全A且请求包和应答包地址不一致
//  if(CHeck_Same_Buf1(pFrame + 1,Addr_AA,6) == 0 && CHeck_Same_Buf1(pFrame + 1,Send_Addr,6) == 0)
//  {
//    return 0;
//  } 
  
  pSrc = pFrame + 10; //数据域起始地址
  //SrcLen = FrameLen - 12; //数据域长度

  //数据域减33
  //Sub_33(pSrc, SrcLen);

  switch(Send_Ctrl)
  {
    case C_READ_DATA: //读数据
      memcpy(&PDI, pSrc, sizeof(PDI));//提取标识
      Sub_33((void*)PDI, 4);
      if(Ctrl_Code != C_READ_DATA_RES_91 || Ctrl_Code != C_READ_DATA_RES_D1 || PDI != Send_PDI)
      {
        Flag = 0;
      }
      break; 
    case C_READ_FOLLOW_DATA://读后续数据
      break; 
    case C_SET_DATA: //写数据
      memcpy(&PDI, pSrc, sizeof(PDI)); 
      Sub_33((void*)PDI, 4);
      break; 
    case C_FREEZE_DATA: //冻结
      break;
    case C_ADJUST_TIME: //广播校时
      break;
    case C_SET_ADDR: //写表地址
      break;
    case C_READ_ADDR://读通信地址
      if(CHeck_Same_Buf1(pFrame + 1,pSrc,6) == 0)
      {
        Flag = 0;
      }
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
  default:
    break;
  }
    return Flag;
}

//645帧信息的提取，地址，控制码，标识
//pFrame 发送帧的645帧
//FrameLen 发送帧的645帧长度
//Send_Addr, 返回发送帧的表地址
//Send_PDI, 返回发送帧的数据标识
//Send_Ctrl, 返回发送帧的控制码
//主动请求包提取成功返回2，提取失败0, 应答包返回1，不需要提取
uint8 Get_DLT645_Addr_PID_Ctrl_Proc(uint8* pFrame, uint8 FrameLen, uint8* Send_Addr, uint32 *Send_PDI, uint8 *Send_Ctrl)
{
  uint8 Ctrl_Code;//SrcLen; 
  uint8* pSrc; 

  //帧格式检查
  if(Check_Frame_Format(pFrame, FrameLen) == 0)
  {
    return 0;
  } 
  
  //提取控制码
  Ctrl_Code = *(pFrame + 8);
  *Send_Ctrl = Ctrl_Code;
  switch(Ctrl_Code)
  {
    case C_REMOTE_AUTH_RES_83://远程认证正常应答
    case C_REMOTE_AUTH_RES_C3://远程认证异常应答
    case C_UPDATA_MODULE_84://管理单元与负载识别模块的升级数据交互正常应答
    case C_UPDATA_MODULE_C4://管理单元与负载识别模块的升级数据交互异常应答
    case C_READ_DATA_RES_91://读数据正常应答，无后续应答
    case C_READ_DATA_RES_B1://读数据正常应答，有后续应答
    case C_READ_DATA_RES_92://读后续正常应答,无后续应答
    case C_READ_DATA_RES_B2://读后续正常应答,有后续应答
    case C_READ_DATA_RES_D1://读数据异常应答
    case C_SET_DATA_RES_94://写数据正常应答
    case C_SET_DATA_RES_D4://写数据异常应答
    case C_SET_FOLLOW_DATA_RES_90://写后续数据正常应答
    case C_SET_FOLLOW_DATA_RES_D0://写后续数据异常应答
    case C_METER_MANAGE_86://计量芯交互管理芯正常应答
    case C_METER_MANAGE_C6://计量芯交互管理芯异常应答
    case C_READ_ADDR_RES_93://读通信地址正常应答，从站异常不应答
    case C_SET_ADDR_RES_95://写通信地址正常应答，从站异常不应答
    case C_SET_DATA_RES_96://冻结命令正常应答
    case C_SET_DATA_RES_D6://冻结命令异常应答
    case C_SET_COM_BAUD_RES_97://更改通信速率正常应答
    case C_SET_COM_BAUD_RES_D7://更改通信速率异常应答
    case C_SET_PSW_RES_98://修改密码正常应答
    case C_SET_PSW_RES_D8://修改密码异常应答
    case C_CLR_DEMAND_RES_99://最大需量清零正常应答
    case C_CLR_DEMAND_RES_D9://最大需量清零异常应答
    case C_CLR_ALL_RES_9A://电表清零正常应答
    case C_CLR_ALL_RES_DA://电表清零异常应答
    case C_CLR_EVENT_RES_9B://事件清零正常应答
    case C_CLR_EVENT_RES_DB://事件清零异常应答
    case C_CTRL_RES_9C://控制命令正常应答
    case C_CTRL_RES_DC://控制命令异常应答
    case C_PORT_RES_9D://多功能端子输出正常应答
    case C_PORT_RES_DD://多功能端子输出异常应答
      return 1;//应答包返回1
    default:
      break;
  }
  
  //提取表地址
  memcpy(Send_Addr, pFrame + 1, 6);
  
  pSrc = pFrame + 10; //数据域起始地址
  //SrcLen = FrameLen - 12; //数据域长度

  //数据域减33
  //Sub_33(pSrc, SrcLen);

  switch(Ctrl_Code)
  {
    case C_READ_DATA: //读数据
      memcpy((void*)Send_PDI, pSrc, 4); //提取标识
      Sub_33((void*)Send_PDI, 4);
      break; 
    case C_READ_FOLLOW_DATA://读后续数据
      break; 
    case C_SET_DATA: //写数据
      memcpy((void*)Send_PDI, pSrc, 4); //提取标识
      Sub_33((void*)Send_PDI, 4);
      break;
    case C_SET_FOLLOW_DATA: //写后续数据帧
    break;
    case C_FREEZE_DATA: //冻结
      break;
    case C_ADJUST_TIME: //广播校时
      break;
    case C_SET_ADDR: //写表地址
      break;
    case C_READ_ADDR://读通信地址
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
  case C_UPDATA_MODULE: //管理单元与负载识别模块的升级数据交互
    break;
  default:
    break;
  }
    return 2;
}









#undef DLT645_C




