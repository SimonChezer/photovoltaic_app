#ifndef DLT645_H
#define DLT645_H

#include "Inos_Types.h"


#undef EXT
#ifdef DLT645_C
#define EXT
#else
#define EXT extern
#endif

//645请求包控制码
#define C_REMOTE_AUTH 0x03 //远程认证
#define C_UPDATA_MODULE 0x04 //管理单元与负载识别模块的升级数据交互
#define C_METER_MANAGE    0x06//计量芯操作管理芯
#define C_ADJUST_TIME      0x08//001000//广播校时
#define C_READ_DATA    0x11//0lO001//读数据
#define C_READ_FOLLOW_DATA 0x12//10010//读后续数据
#define C_READ_ADDR    0x13//100l1//读通信地址
#define C_SET_DATA     0x14//10100//写数据
#define C_SET_FOLLOW_DATA     0x10//10100//写后续数据帧
#define C_SET_ADDR     0x15//10101//写通信地址
#define C_FREEZE_DATA      0x16//10110//冻结命令
#define C_SET_COM_BAUD     0x17//10111//更改通信速率
#define C_SET_PSW      0x18//11000//修改密码
#define C_CLR_DEMAND   0x19//11001//最大需量清零
#define C_CLR_ALL      0x1A//11010//电表清零
#define C_CLR_EVENT    0x1B//110ll//事件清零
#define C_CTRL         0x1C //控制命令
#define C_PORT         0x1D //多功能端子输出
#define C_COM_TEST     0x1E //通信信道检测

//645应答包控制码
#define C_REMOTE_AUTH_RES_83  0x83//远程认证正常应答
#define C_REMOTE_AUTH_RES_C3  0xC3//远程认证异常应答
#define C_UPDATA_MODULE_84  0x84//管理单元与负载识别模块的升级数据交互正常应答
#define C_UPDATA_MODULE_C4  0xC4//管理单元与负载识别模块的升级数据交互异常应答
#define C_READ_DATA_RES_91    0x91//读数据正常应答，无后续应答
#define C_READ_DATA_RES_B1    0xB1//读数据正常应答，有后续应答
#define C_READ_DATA_RES_92    0x92//读后续正常应答,无后续应答
#define C_READ_DATA_RES_B2    0xB2//读后续正常应答,有后续应答
#define C_READ_DATA_RES_D1    0xD1//读数据异常应答
#define C_SET_DATA_RES_94     0x94//写数据正常应答
#define C_SET_DATA_RES_D4     0xD4//写数据异常应答
#define C_SET_FOLLOW_DATA_RES_90     0x90//写后续数据正常应答
#define C_SET_FOLLOW_DATA_RES_D0     0xD0//写后续数据异常应答
#define C_METER_MANAGE_86     0x86//计量芯交互管理芯正常应答
#define C_METER_MANAGE_C6     0xC6//计量芯交互管理芯异常应答
#define C_READ_ADDR_RES_93    0x93//读通信地址正常应答，从站异常不应答
#define C_SET_ADDR_RES_95     0x95//写通信地址正常应答，从站异常不应答
#define C_SET_DATA_RES_96     0x96//冻结命令正常应答
#define C_SET_DATA_RES_D6     0xD6//冻结命令异常应答
#define C_SET_COM_BAUD_RES_97    0x97//更改通信速率正常应答
#define C_SET_COM_BAUD_RES_D7    0xD7//更改通信速率异常应答
#define C_SET_PSW_RES_98       0x98//修改密码正常应答
#define C_SET_PSW_RES_D8       0xD8//修改密码异常应答
#define C_CLR_DEMAND_RES_99    0x99//最大需量清零正常应答
#define C_CLR_DEMAND_RES_D9    0xD9//最大需量清零异常应答
#define C_CLR_ALL_RES_9A      0x9A//电表清零正常应答
#define C_CLR_ALL_RES_DA      0xDA//电表清零异常应答
#define C_CLR_EVENT_RES_9B    0x9B//事件清零正常应答
#define C_CLR_EVENT_RES_DB    0xDB//事件清零异常应答
#define C_CTRL_RES_9C         0x9C//控制命令正常应答
#define C_CTRL_RES_DC         0xDC//控制命令异常应答
#define C_PORT_RES_9D         0x9D//多功能端子输出正常应答
#define C_PORT_RES_DD         0xDD//多功能端子输出异常应答


EXT uint8 Get_Buf_MulitByte_Sum(uint8 *Src,uint16 SrcLen,uint8 ByteGroup,uint8 *Dst,uint8 DstLen);
uint8 Check_DLT645_Frame_Format(uint8* pFrame, uint16 FrameLen);
uint16 Search_DLT645_Frame(uint8 *pSrc,uint16 SrcLen,uint16 *pOffset);

EXT uint8 Check_Frame_Format(uint8* pFrame, uint8 FrameLen);
EXT uint16 Search_Protocol_Frame(uint8 *pSrc,uint16 SrcLen,uint16 *pOffset);
EXT void Sub_33(uint8 *pSrc, uint8 SrcLen);
EXT uint16 DLT645_Data_Pack(uint8 Addr[], uint8 Ctrl_Code, uint8* pSrc, uint16 SrcLen, uint8* pDst, uint8* pDst_Start, uint16 DstLen);
EXT uint8 Check_Rcv_DLT645_Data_Proc(uint8* pFrame, uint8 FrameLen, uint8* Send_Addr, uint32 Send_PDI, uint8 Send_Ctrl);
EXT uint8 Get_DLT645_Addr_PID_Ctrl_Proc(uint8* pFrame, uint8 FrameLen, uint8* Send_Addr, uint32 *Send_PDI, uint8 *Send_Ctrl);

EXT uint16 Search_DLT645_Frame_Spi(uint8 *pSrc,uint16 SrcLen,uint16 *pOffset);


#endif
