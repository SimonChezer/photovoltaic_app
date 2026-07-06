#ifndef INOS_NORMAL_APP_INFO_CFG_H
#define INOS_NORMAL_APP_INFO_CFG_H

#include "Inos_define.h"
#include "Inos_Drv_Api.h"


//用户定义APP信息块中的参数，一般只需要定义以下参数
#define APP_FAC_ID                 0x00     //APP厂家编号--南网科技代表0x00
#define APP_TYPE                   0x0004   //APP类别

#define APP_PROD_ID               0x03          //产品编号，常规系统：0x02单相、0x03三相 ；电能质量系统：0x04单相、0x05三相

#define APP_NAME                   "PVAPP"   //APP名称
#define APP_VER                    0x0010     //APP版本
#define APP_DEPEND_OS_VER          0x4010     //APP依赖的OS版本
//#define APP_DEPEND_DRV_VER         0x01     //APP依赖的驱动版本
//#define APP_DEPEND_COMP_VER        0x01     //APP以来的组件版本

#define APP_PROPERTY              0x02        //程序特征字

#define APP_SLICE_TICKS           0x1

#define APP_RAM_SIZE               64      //APP运行的Ram大小，以K为单位


#define APP_COMM_DATA_ID_NUM       29       //APP上行通信数据项
#define APP_COMM_DATA_IDS           {\
                                    {0x02E60101,255},{0x02E60201,255},{0x02E60301,255},{0x02E60401,255},{0x02E60501,255},{0x02E60F01,255},\
                                    {0x04E60001,1},{0x04E60101,255},{0x04E60201,255},{0x04E60301,255},{0x04E60401,255},{0x04E60501,255},\
                                    {0x04E60601,255},{0x04E60701,255},{0x04E60801,255},{0x04E60901,255},{0x04E60A01,255},{0x04E60B01,255},\
                                    {0x04E60C01,255},{0x04E61001,1},\
                                    {0x03E60001,255},{0x03E60101,255},{0x03E60201,255},{0x03E60301,255},{0x03E60401,255},{0x03E60501,255},\
                                    {0x03E60601,255},{0x03E60701,255},{0x08E60001,255}}



// 设置量测单元数据项
#define APP_ALLOWSET_METERPARA_ID_NUM 1
#define APP_ALLOWSET_METERPARA_IDS  {0xFFFFFFFF,}

// 可发送的通信通道消息队列
#define APP_COMM_DST_ADDR_NUM 3
#define APP_COMM_DST_ADDRS {INOS_CH_EXTMOD_ID,INOS_CH_CARRIER_ID,INOS_CH_UARTMETER_ID}


#define APP_STORAGE_SIZE      4

#define APP_DRV_NUM     4
#define APP_DRV_INFO    { \
  USART_EXTMOD_DEVICE_ID, DEVICE_AUTH_READ, \
  EXTFLASH_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL, \
  I2C_EEPROM_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL, \
  SOUTH_485_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL, \
}
 //WIRELESS_RST_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL, //南向无线通道复位引脚
 //WIRELESS_UART_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL, //南向无线通道串口
 //SOUTH_485_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL, //南向485通道


#define APP_MAX_SYS_RAM_SIZE      (16)
#define APP_TASK_NUM              0x06



//#define APP_PUSH_MSG_QUEUE_SIZE 0x00
//#define APP_EMERGE_MSG_QUEUE_SIZE 0x00
//#define APP_NORMAL_MSG_QUEUE_SIZE 0x00


#endif
