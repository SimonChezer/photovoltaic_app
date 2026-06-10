#ifndef INOS_APP_INFO_H
#define INOS_APP_INFO_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
  

#include "Inos_Types.h"
#include "Inos_App_Base_Info.h"

//开发者请勿修改此文件!!!!

//APP信息块在代码中的位置偏移
#define APP_INFO_OFFSET 0x800
//通信标识最大个数
#define MAX_COMM_DATA_ID_NUM 50
//允许调用驱动最大个数
#define MAX_DRV_NUM 50
//允许通信目标地址最大个数(本APP作为通信发起方)
#define MAX_COMM_DST_ADDR_NUM 20
//允许使用最大组件数
#define MAX_ALLOWSET_METERPARA_ID_NUM 50
//允许使用最大组件数
#define MAX_COMP_NUM 10

//描述APP信息块的结构体
#pragma pack(1)
typedef struct
{
  uint8 Head;                       //头，固定为0x68
  uint16 Len;                       //长度
  
  APP_BASE_INFO                     //APP基本信息
    
  uint8 DrvNum;                     //允许驱动个数
  uint8 DrvInfo[MAX_DRV_NUM * 2];   //最多50个驱动权限,每个驱动两个字节，第0字节表示编号，第1字节表示权限。
  
  uint8 CompNum;                    //允许使用的组件个数
  uint8 CompIds[MAX_COMP_NUM];          //允许使用的组件编号数组
  
  uint8 CommDstAddrNum;             //允许通信的目标地址个数
  uint16 CommDstAddrs[MAX_COMM_DST_ADDR_NUM];        //目标地址数组 
  
  //以上内容在任何业务平台上均适用，以下部分跟具体业务相关，如变更为698通信协议，则下部分可能修改
  
  uint8 CommDataIdNum;              //通信数据项组数，最多50组
  uint32 CommDataIds[MAX_COMM_DATA_ID_NUM][2];     //最多50组
  
  uint8 AllowCtrlMeter;        //是否允许发645控制命令控制基表,0表示不允许，1表示允许
  
  uint8 AllowSetMeterParaIdNum; //允许设置的表计参数项个数
  uint32 AllowSetMeterParaIds[MAX_ALLOWSET_METERPARA_ID_NUM];     //最大不超过50项目
  
  uint8 MaxEsamConns;         //最大Esam连接数，只有南向安全传输类APP需要配置
  uint8 Reserved1[19];        //保留待用
  
  uint16 Crc;                       //校验
  uint8 Tail;                       //固定为0x16
}App_Info_t;
#pragma pack()

#define APP_INFO_TYPE_LEN sizeof(App_Info_t)


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif
