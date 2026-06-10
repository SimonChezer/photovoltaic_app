#ifndef INOS_APP_INFO_CFG_H
#define INOS_APP_INFO_CFG_H

//注意：这只是一个给开发者提供参考的模板文件，不要加入到正式工程中！！！


//用户定义APP信息块中的参数，一般只需要定义以下参数
#define APP_FAC_ID                 0x00     //APP厂家编号--南网科技代表0x00
#define APP_TYPE                   0x0001   //APP类别，0x0001表示负荷辨识APP
#define APP_NAME                   "Comm"   //APP名称
#define APP_VER                    0x0010     //APP版本，V1.0
//#define APP_DEPEND_OS_VER          0x01     //APP依赖的OS版本
//#define APP_DEPEND_DRV_VER         0x01     //APP依赖的驱动版本
//#define APP_DEPEND_COMP_VER        0x01     //APP以来的组件版本
#define APP_RAM_SIZE               32      //APP运行的Ram大小，以K为单位
//#define APP_TASK_NUM             2        //APP的子任务个数，默认为2，不可超过4

#define APP_COMM_DATA_ID_NUM       2       //APP上行通信数据组数

/*
APP上行通信数据标识,每个数组元素表示一组数据标识，第0个元素表示起始通信标识，第1个元素表示连续多少个（含自身,0和1都表示1个）
以下面配置为例说明：{0xFFFF0001，0}表示仅0xFFFF0001一个标识，{0xFFFF0100，3}表示三个标识：0xFFFF0100、0xFFFF0101、0xFFFF0102
*/
#define APP_COMM_DATA_IDS          {{0xFFFF0001，0}, {0xFFFF0100，3}}  

//定义仿真APP起始地址,非仿真状态不定义该宏
#define APP_SIMU_ROM_START_ADDR     0x00
#endif
