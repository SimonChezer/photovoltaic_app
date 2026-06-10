#define INOS_APP_INOF_C
#include "Inos_App_Info.h"
#include "Inos_App_Info_Cfg.h"

//开发者请勿修改此文件!!!!

//产品ID
#ifndef APP_PROD_ID
#define APP_PROD_ID 0x02
#endif

//APP依赖的硬件版本号
#ifndef APP_DEPEND_HARDWARE_VER
#define APP_DEPEND_HARDWARE_VER 0x01
#endif

//APP依赖的OS版本号
#ifndef APP_DEPEND_OS_VER
#define APP_DEPEND_OS_VER 0x4010
#endif

//APP依赖的驱动版本号
#ifndef APP_DEPEND_DRV_VER
#define APP_DEPEND_DRV_VER 0x0010
#endif

//APP依赖的组件版本号
#ifndef APP_DEPEND_COMP_VER
#define APP_DEPEND_COMP_VER 0x0010
#endif

//使用的开发库版本号：V2.9
#define APP_DEV_LIB_VER 0x0029

//APP程序特征字
#ifndef APP_PROPERTY
#define APP_PROPERTY 0x00
#endif

//只有小App编译
#if (APP_PROPERTY & 0x80)
  #include "GVar_Type.h"
  #define APP_RAM_SIZE     ((sizeof(S_Global_Var) % 1024) == 0 ?  (sizeof(S_Global_Var) / 1024) : (sizeof(S_Global_Var) / 1024) + 1)      
  
  #ifndef LAPP_MOUDLE
  #error "No definition -->LAPP_MOUDLE"
  #endif
#endif

//APP优先级
#ifndef APP_PRIORITY
#define APP_PRIORITY 0x00
#endif

//APP任务数
#ifndef APP_TASK_NUM
#define APP_TASK_NUM 0x02
#endif


//APP时间片个数
#ifndef APP_SLICE_TICKS
#define APP_SLICE_TICKS 0x01
#endif


//APP使用的最大系统内存，1KB为单位
#ifndef APP_MAX_SYS_RAM_SIZE
#define APP_MAX_SYS_RAM_SIZE 0x04
#endif

//APP普通消息队列长度，256B为单位
#ifndef APP_NORMAL_MSG_QUEUE_SIZE
#define APP_NORMAL_MSG_QUEUE_SIZE 0x04
#endif

//APP紧急消息队列长度，256B为单位
#ifndef APP_EMERGE_MSG_QUEUE_SIZE
#define APP_EMERGE_MSG_QUEUE_SIZE 0x04
#endif

//APP推送消息队列长度，256B为单位
#ifndef APP_PUSH_MSG_QUEUE_SIZE
#define APP_PUSH_MSG_QUEUE_SIZE 0x00
#endif

//APP的Flash数据存储空间大小，128KB为单位
#ifndef APP_STORAGE_SIZE
#define APP_STORAGE_SIZE 8
#endif

//APP使用驱动个数
#ifndef APP_DRV_NUM
#define APP_DRV_NUM 0
#endif

//软件版本日期
#ifndef APP_SOFTWARE_VER_DATE
#define APP_SOFTWARE_VER_DATE "250410"
#endif

//驱动权限信息，包含驱动id和驱动权限，数组内元素个数要与 APP_DRV_NUM 一致
#ifndef APP_DRV_INFO
#define APP_DRV_INFO {0}
#endif

//APP消息队列目标通信地址个数
#ifndef APP_COMM_DST_ADDR_NUM
#define APP_COMM_DST_ADDR_NUM 1
#endif

//APP消息队列通信目标地址数组,默认是计量单元串口通道，数组内元素个数要与 APP_COMM_DST_ADDR_NUM 一致
#ifndef APP_COMM_DST_ADDRS
#define APP_COMM_DST_ADDRS {INOS_CH_SPIMETER_ID}
#endif

//APP使用组件个数
#ifndef APP_COMP_NUM
#define APP_COMP_NUM 0
#endif

//APP使用组件id数组，数组内元素个数要与 APP_COMP_NUM 一致
#ifndef APP_COMP_IDS
#define APP_COMP_IDS {0}
#endif


//是否允许对量测单元发控制命令
#ifndef APP_ALLOW_CTRL_METER
#define APP_ALLOW_CTRL_METER 0
#endif

//允许设置量测单元的参数个数
#ifndef APP_ALLOWSET_METERPARA_ID_NUM
#define APP_ALLOWSET_METERPARA_ID_NUM 0
#endif

//允许设置量测单元的参数通信标识数组，数组内元素个数要与 APP_ALLOWSET_METERPARA_ID_NUM 一致
#ifndef APP_ALLOWSET_METERPARA_IDS
#define APP_ALLOWSET_METERPARA_IDS {0}
#endif

#ifndef APP_MAX_ESAM_CONNS
#define APP_MAX_ESAM_CONNS 0
#else
  #define APP_PROPERTY_CH     ((APP_PROPERTY & 0x1C) >> 2)

  //当不是扩展接口管理类APP，或者 APP_MAX_ESAM_CONNS > 管理的通道数时报错
  #if (APP_MAX_ESAM_CONNS > 3 || APP_MAX_ESAM_CONNS < 0)
  #error "Config error -->APP_MAX_ESAM_CONNS"
  #endif

  #if (APP_PROPERTY_CH == 0x00)
    #if (APP_MAX_ESAM_CONNS > 0)
    #error "Config error -->APP_MAX_ESAM_CONNS"
    #endif
  #endif

  #if ((APP_PROPERTY_CH == 0x01) || (APP_PROPERTY_CH == 0x02) || (APP_PROPERTY_CH == 0x04))
    #if (APP_MAX_ESAM_CONNS > 1)
    #error "Config error -->APP_MAX_ESAM_CONNS"
    #endif
  #endif

  #if ((APP_PROPERTY_CH == 0x03) || (APP_PROPERTY_CH == 0x05) || (APP_PROPERTY_CH == 0x06))
    #if (APP_MAX_ESAM_CONNS > 2)
    #error "Config error -->APP_MAX_ESAM_CONNS"
    #endif
  #endif

#endif

#define INIT(x, y) .x=y

// 此常量数组必须在此文件中第一个被定义！！！
const __root App_Info_t App_Info =
{
  INIT(Head,  0x68),                                                            //头，固定为0x68 
  INIT(Len,   APP_INFO_TYPE_LEN-6),                                             //长度，固定填？算出来后再填
  
  INIT(AttriCode,  0x04),                                                       //特征码，固定为0x04
  INIT(ProductId,  APP_PROD_ID),                                                //产品ID, 固定为0x00
  INIT(AppType,  APP_TYPE),                                                     //APP类别
  INIT(Name,  APP_NAME),                                                        //APP名称
  INIT(FacId,  APP_FAC_ID),                                                     //APP厂家编号
  INIT(SoftwareVer,  APP_VER),                                                  //APP软件版本号
  
  INIT(DependHardwareVer,  APP_DEPEND_HARDWARE_VER),                          //运行依赖的硬件版本号
  INIT(DependOSVer,  APP_DEPEND_OS_VER),                                      //依赖的OS版本号
  INIT(DependDrvVer, APP_DEPEND_DRV_VER),                                     //依赖的驱动版本号
  INIT(DependCompVer,  APP_DEPEND_COMP_VER),                                  //依赖的组件版本号
  INIT(DevLibVer,  APP_DEV_LIB_VER),                                          //使用的开发库版本号
  
  INIT(Property, APP_PROPERTY),                                                 //程序运行特征字
  
  INIT(FileSize, 0x00),                                                        //bin文件大小--开发者不需填写
  INIT(FileCrc,  0x00),                                                        //Bin文件CRC--开发者不需填写
  
  INIT(RamSize,  APP_RAM_SIZE),                                                //使用的RAM大小,以KB为单位 
//  INIT(MainTaskStackSize, APP_MAIN_TASK_STACK_SIZE),                         //主任务堆栈大小,以字节为单位 
  INIT(Priority,  APP_PRIORITY),                                                //任务优先级
  INIT(TaskNum,  APP_TASK_NUM),                                                //任务数
  INIT(SliceTicks,  APP_SLICE_TICKS),                                         // APP 时间片个数，2 字节，默认填0   
  INIT(MaxSysRamSize, APP_MAX_SYS_RAM_SIZE),                                 //使用的最大系统内存大小,以1KB为单位
  
  INIT(NormalMsgQueueSize, APP_NORMAL_MSG_QUEUE_SIZE),                          //普通消息队列大小,以256B为单位
  INIT(EmergMsgQueueSize, APP_EMERGE_MSG_QUEUE_SIZE),                           //紧急消息队列大小,以256B为单位
  INIT(PushMsgQueueSize,  APP_PUSH_MSG_QUEUE_SIZE),                             //推送消息队列大小,以256B为单位
  INIT(StorageSize, APP_STORAGE_SIZE),                                          //数据存储大小,以KB为单位 
  
  INIT(SoftwareVerDate, APP_SOFTWARE_VER_DATE),                                 //软件版本日期
  
  INIT(DrvNum, APP_DRV_NUM),                                                   //允许驱动个数，普通APP填0
  INIT(DrvInfo, APP_DRV_INFO),                                                 //最多50个驱动权限,每个驱动两个字节，第0字节表示编号，第1字节表示权限。 
  
  INIT(CompNum, APP_COMP_NUM),                                                 //允许使用的组件个数，普通APP填0
  INIT(CompIds, APP_COMP_IDS),                                                 //允许使用的组件编号数组
  
  INIT(CommDstAddrNum, APP_COMM_DST_ADDR_NUM),                               //允许通信的目标地址个数
  INIT(CommDstAddrs, APP_COMM_DST_ADDRS),                                     //目标地址数组，只有计量单元通道         
  
  //以上内容在任何业务平台上均适用，以下部分跟具体业务相关，如变更为698通信协议，则下部分可能修改
  
  INIT(CommDataIdNum, APP_COMM_DATA_ID_NUM),                                 //通信数据项个数，最多50个
  INIT(CommDataIds, APP_COMM_DATA_IDS),                                       //最大不超过50项目
 
  INIT(AllowCtrlMeter, APP_ALLOW_CTRL_METER),                                  //是否发645控制命令允许控制基表,0表示不允许，1表示允许
  
  INIT(AllowSetMeterParaIdNum, APP_ALLOWSET_METERPARA_ID_NUM),                 //允许设置的表计参数项个数
  INIT(AllowSetMeterParaIds, APP_ALLOWSET_METERPARA_IDS),                      //最大不超过50项目
  
  INIT(MaxEsamConns, APP_MAX_ESAM_CONNS),                                      //最大允许Esam连接数

  INIT(Crc, 0x00),                                                              //校验，填0x00
  INIT(Tail, 0x16)                                                              //固定为0x16
  

};
