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


#ifndef __INOS_DLT698_API_H__
#define __INOS_DLT698_API_H__




#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef EXT
#ifdef  INOS_DLT698_API_C
#define EXT
#else
#define EXT extern
#endif


#define CH_ID_TYPE                Os_Uch_t

///APPtype和698协议逻辑地址映射
typedef struct
{
  uint16 APP_Type;  ///<APPTYPE
  uint8 Logic_Addr;///<698逻辑地址
}S_Apptype_Logicaddr_Struct;

///APPtype和698协议APP名称的映射
typedef struct
{

  uint16 APP_Type; ///<APP类别
  char App_Name[20];///<APP名称
  
}S_Apptype_Appname_Struct;

#define LIB_PRM_CLIENT_RESPONSE       0 //客户机对服务器上报的响应.服务器接收
#define LIB_PRM_CLIENT_REQUEST        1 //客户机发起的请求，服务器接收
#define LIB_PRM_SERVER_NOTIFICATION   2 //服务器发起的上报
#define LIB_PRM_SERVER_RESPONSE       3 //服务器对客户机请求的响应

typedef union //控制域C
{
    uint8   byte;
    
    struct
    {
        uint8 Func: 3; //功能码
        uint8 SC:1;    //扰乱码
        uint8 BL: 1;   //保留
        uint8 SEC:1;   //分帧标志位
        uint8 DIR_PRM:2;   //传输方向位,启动标志位
    }bits;
}LIB_UN_CTRL_698;

typedef union // SA 
{
    uint8   byte;    
    struct
    {
        uint8 Serv_Addr_Len: 4; //地址长度N：bit0~bit3
        uint8 Logic_Addr: 2;   //逻辑地址：bit4~bit5
        uint8 SA_Type: 2;      //地址类型：bit6~bit7
    }bits;
}LIB_UN_SA_698;


typedef struct //控制域C
{
  uint16 Frame_ID: 12; //子帧序号
  uint16 BL: 2;   //保留
  uint16 Frame_Type:2;   //帧类型，0起始帧,1最后帧,2确认帧,3中间帧
}LIB_FRAME_TYPE_INFO;



typedef struct //
{     
  uint8 Head;
  //uint16 Link_Data_Len;
  
  LIB_UN_CTRL_698 ctrl; //控制码
  LIB_UN_SA_698 SA;
  uint8 Extend_Addr; // 扩展逻辑地址--------PUCK
  uint8 Ch_Id;  //通道号
  uint8 *SA_Ptr; //服务器地址，最长16字节  
  uint8 SA_Len;//服务器地址长度
  uint16 Apdu_Data_Len; //数据长度
  uint8 CA_698;   //CA
  uint8 Group_Broad_SA_Lowest_Half_Byte;    //收到的组地址或广播地址的最低半字节
  uint8 Serv_Type; //当前服务
  uint8 *pAPDU;                 //指针：APDU数据内容 
  
  //分片帧的信息
  LIB_FRAME_TYPE_INFO Child_Frame;  
  
  uint16 CS1_CS2;
  uint8 Tail;
}LIB_LINK_698_INFO;


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif


