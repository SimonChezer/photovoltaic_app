#ifndef INOS_APP_BASE_INFO_H
#define INOS_APP_BASE_INFO_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
  
#define APP_BASE_INFO       uint8 AttriCode;            /*特征码，固定为0x04*/     \
                            uint16 ProductId;           /*产品ID, 固定为0x00,表示智慧单元*/     \
                            uint16 AppType;             /*APP类别*/     \
                            char Name[10];              /*APP名称*/     \
                            uint16 FacId;               /*APP厂家编号*/     \
                            uint16 SoftwareVer;         /*APP软件版本号*/     \
                            uint8 DependHardwareVer;    /*AP运行依赖的硬件版本号*/     \
                            uint16 DependOSVer;         /*依赖的OS版本号*/     \
                            uint16 DependDrvVer;        /*依赖的驱动版本号*/     \
                            uint16 DependCompVer;       /*依赖的组件版本号*/     \
                            uint16 DevLibVer;           /*使用的开发库版本号*/     \
                            uint8 Property;             /*程序运行特征字*/     \
                            uint32 FileSize;            /*bin文件大小,固定为0--开发者不需填写*/     \
                            uint32 FileCrc;             /*Bin文件CRC,固定为0--开发者不需填写*/     \
                            uint16 RamSize;             /*使用的RAM大小，KB为单位*/     \
                            uint8 TaskNum;              /*任务数*/     \
                            uint8 Priority;             /*任务优先级*/     \
                            uint8 SliceTicks;           /*APP 时间片个数，1 字节，默认填0*/     \
                            uint8 MaxSysRamSize;        /*使用的最大系统内存大小，1024B为单位*/     \
                            uint8 NormalMsgQueueSize;   /*普通消息队列大小，256B为单位*/     \
                            uint8 EmergMsgQueueSize;    /*紧急消息队列大小，256B为单位*/     \
                            uint8 PushMsgQueueSize;     /*推送消息队列大小，256B为单位*/     \
                            uint16 StorageSize;         /*Flash数据存储大小，128KB为单位*/     \
                            char SoftwareVerDate[6];   /*软件版本日期* 格式:"250410"*/ \
                            uint8 Reserved0[14];       /*保留待用*/
                              
#ifdef __cplusplus
}
#endif /* __cplusplus */
                            
#endif

