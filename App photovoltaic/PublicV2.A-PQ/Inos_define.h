#ifndef __INOS_DEFINE_H__
#define __INOS_DEFINE_H__


#include "Inos_Types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#define INOS_INLINE                     inline
#define INOS_STATIC_INLINE              static INOS_INLINE

#define INOS_ROM_START                    0x8000000          
#define INOS_ROM_END                      0x83FFFFF        
#define INOS_RAM_START                    0x20000000
#define INOS_RAM_END                      0x200FFFFF        


#define INOS_RAM_INLEGAL(p)            (((uint32_t)p<INOS_RAM_START) || ((uint32_t)p>INOS_RAM_END))
#define INOS_ROM_INLEGAL(p)            (((uint32_t)p<INOS_ROM_START) || ((uint32_t)p>INOS_ROM_END))



#define INOS_CH_EXTMOD_ID             0xFF00             ///< 通信单元
#define INOS_CH_CARRIER_ID          (INOS_CH_EXTMOD_ID+1)///< 载波
#define INOS_CH_UARTMETER_ID        (INOS_CH_EXTMOD_ID+2)///< 基表UART 抄扩展模块
#define INOS_CH_UARTDEBUG_ID        (INOS_CH_EXTMOD_ID+3)///< 调试UART,shell口 
#define INOS_CH_BLUETOOTH_ID        (INOS_CH_EXTMOD_ID+4)///< 蓝牙
#define INOS_CH_SPIMETER_ID         (INOS_CH_EXTMOD_ID+5)///< 扩展模块抄读基表数据口
#define INOS_CH_SPIESAM_ID          (INOS_CH_EXTMOD_ID+6)///< ESAM SPI
#define INOS_CH_SOUTH_485_ID        (INOS_CH_EXTMOD_ID+7)///< 南向 485

/*  通道 的 id 范围 */
#define INOS_MIN_CH_ID              INOS_CH_EXTMOD_ID
#define INOS_MAX_CH_ID             INOS_CH_SOUTH_485_ID
#define INOS_CH_NUM                (INOS_MAX_CH_ID-INOS_MIN_CH_ID+1)

/*  任务时间片优先级范围 */
#define INOS_MIN_SLICE_PRIO          0
#define INOS_MAX_SLICE_PRIO          31


/*  用户 APP 的 App type 范围 */
#define INOS_MIN_USER_APP_TYPE   0x0000
#define INOS_MAX_USER_APP_TYPE   0xFDFF


/*  系统 APP 的 App type 范围 */
#define INOS_MIN_SYS_APP_TYPE   0xFE00
#define INOS_MAX_SYS_APP_TYPE   0xFEFF

  
#define INOS_APP_TYPE_NULL      0xFFFF

/*  APP 的 id 范围 */
#define INOS_MIN_APP_ID              INOS_MIN_USER_APP_TYPE
#define INOS_MAX_APP_ID              INOS_MAX_SYS_APP_TYPE


#define INOS_APP_BOOT0_TYPE             0xFE00  ///< Boot0
#define INOS_APP_PARA_TYPE              0xFE01
#define INOS_APP_DRV_TYPE               0xFE02
#define INOS_APP_COMP_TYPE              0xFE03
#define INOS_APP_OS_TYPE                0xFE04
#define INOS_APP_SYS_TOTAL_TYPE         0xFE05  ///< 系统整体App

#define INOS_APP_COM_TYPE               0xFE06
#define INOS_APP_BOOT1_TYPE             0xFE07  ///< boot1
#define INOS_APP_SYS_TYPE               0xFE08 ///< APP3(系统管理)

#define INOS_APP_CONTAINER_TYPE         0xFDEF ///< 容器APP
#define INOS_APP_SIMU_TYPE              0xFDF0 ///<   APP8(仿真)      
#define INOS_APP_TEST_TYPE              0xFDF1  ///<  测试APP
#define INOS_APP_OPT_TYPE               0xFDF2        ///<  运维APP
#define INOS_APP_METER_TEST_TYPE        0xFDF4 ///< (基表测试)


/* 判定是否是App */
#if (INOS_MIN_APP_ID >0)
#define INOS_IS_APP(Type)   ((Type >= INOS_MIN_APP_ID) && (Type <= INOS_MAX_APP_ID))
#else
#define INOS_IS_APP(Type)   (Type <= INOS_MAX_APP_ID)
#endif


/* 判定是否是系统级App */
#if (INOS_MIN_SYS_APP_TYPE >0)
#define INOS_IS_SYS_APP(Type)   ((Type >= INOS_MIN_SYS_APP_TYPE) && (Type <= INOS_MAX_SYS_APP_TYPE))
#else
#define INOS_IS_SYS_APP(Type)   (Type <= INOS_MAX_SYS_APP_TYPE)
#endif

/* 判定是否是用户级App */
#if (INOS_MIN_USER_APP_TYPE >0)
#define INOS_IS_USER_APP(Type)   ((Type >= INOS_MIN_USER_APP_TYPE) && (Type <= INOS_MAX_USER_APP_TYPE))
#else
#define INOS_IS_USER_APP(Type)   (Type <= INOS_MAX_USER_APP_TYPE)
#endif


#if (INOS_MIN_CH_ID>0)
#define INOS_IS_CH(Type)   ((Type >= INOS_MIN_CH_ID) && (Type <= INOS_MAX_CH_ID))
#else
#define INOS_IS_CH(Type)   (Type <= INOS_MAX_CH_ID)
#endif

/* 即不是App，也不是通道 */
#define INOS_NOT_APP_OR_CH(Type)        (!(INOS_IS_APP(Type) || INOS_IS_CH(Type)))

  
/* App特征字 Bit位定义 */
#define INOS_APP_PROPERTY_CAL           ((uint8)(0x01 << 0))    ///< 计算类APP
#define INOS_APP_PROPERTY_EXTMOD        ((uint8)(0x01 << 1))    ///< 扩展模组管理APP
#define INOS_APP_PROPERTY_SOUTH485      ((uint8)(0x01 << 2))    ///< 南向485管理APP
#define INOS_APP_PROPERTY_SOUTHCAN      ((uint8)(0x01 << 3))    ///< 南向CAN管理APP
#define INOS_APP_PROPERTY_WIRELESS      ((uint8)(0x01 << 4))    ///< 无线模组管理APP
#define INOS_APP_PROPERTY_LITTLE        ((uint8)(0x01 << 7))    ///< 小APP类


#define INOS_IS_CAL_APP(Property)       (Property & INOS_APP_PROPERTY_CAL)          ///< 判断是否为计算类APP
#define INOS_IS_EXTMOD_APP(Property)    (Property & INOS_APP_PROPERTY_EXTMOD)       ///< 判断是否为扩展模组管理APP
#define INOS_IS_SOUTH485_APP(Property)  (Property & INOS_APP_PROPERTY_SOUTH485)     ///< 判断是否为南向485管理APP
#define INOS_IS_SOUTHCAN_APP(Property)  (Property & INOS_APP_PROPERTY_SOUTHCAN)     ///< 判断是否为南向CAN管理APP
#define INOS_IS_WIRELESS_APP(Property)  (Property & INOS_APP_PROPERTY_WIRELESS)     ///< 判断是否为南向无线模组管理APP
#define INOS_IS_LITTLE_APP(Property)    (Property & INOS_APP_PROPERTY_LITTLE)       ///< 判断是否为小APP类

  
  
#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif


