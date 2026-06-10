#ifndef INOS_NORMAL_APP_INFO_CFG_H
#define INOS_NORMAL_APP_INFO_CFG_H


#include "Inos_define.h"
#include "Inos_Drv_Api.h"


//用户定义APP信息块中的参数，一般只需要定义以下参数
#define APP_FAC_ID                 0x00     //APP厂家编号--南网科技代表0x00
#define APP_TYPE                   1//INOS_APP_SIMU_TYPE   //APP类别

#define APP_PROD_ID                 0x05    //产品编号，0x04单相、0x05三相


#define APP_NAME                   "LApp1"   //APP名称
#define APP_VER                    0x0010     //APP版本
#define APP_DEPEND_OS_VER          0x4010     //APP依赖的OS版本

#define APP_PROPERTY              0x80        //程序特征字（littleAPP）


// 数据标识
#define APP_COMM_DATA_ID_NUM       1       //APP上行通信数据项
#define APP_COMM_DATA_IDS          {{0x0,1}, }  //APP上行通信数据标识


// 设置量测单元数据项
#define APP_ALLOWSET_METERPARA_ID_NUM 1
#define APP_ALLOWSET_METERPARA_IDS  {0x00000000,}

// 可发送的通信通道消息队列
#define APP_COMM_DST_ADDR_NUM 3
#define APP_COMM_DST_ADDRS {INOS_CH_EXTMOD_ID,INOS_CH_UARTMETER_ID,INOS_CH_SPIMETER_ID}


#define APP_STORAGE_SIZE 1


#define APP_DRV_NUM     1
#define APP_DRV_INFO    { \
  METER_SPI_DEVICE_ID, DEVICE_AUTH_READ|DEVICE_AUTH_WRITE|DEVICE_AUTH_CTRL,\
}



#define APP_MAX_SYS_RAM_SIZE      (0)
#define APP_TASK_NUM              0x00





#endif
