/** 
  * @brief  系统参数格式及其操作定义
  * @author  
  * @date   2024-01-18 
  * @version  001 
  * @copyright 
  */



#ifndef INOS_PARA_API_H
#define INOS_PARA_API_H


#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


#undef  EXT
#ifndef INOS_PARA_API_C
#define EXT extern
#else
#define EXT
#endif




/*****************************产品编号  定义****************************/
#define PRODUCT_NO_CP_UNIT          0x0000          ///< 计算单元



/*****************************系统参数类别  定义****************************/
#define BOOT_FIRST_PARA     0xFF            ///< Boot初次运行特征字
#define SYS_HARD_PARA       0x00            ///< 硬件参数
#define SYS_CFG_PARA        0x01            ///< 系统配置参数
#define STORAGE_REGION_PARA 0x02            ///< 储存器分区参数
#define PROG_RUN_PARA       0x03            ///< 程序参数
#define APP_INFO            0x04            ///< APP信息块
#define ROM_BLOCK_PARA      0x05            ///< ROM分块参数
#define RAM_BLOCK_PARA      0x06            ///< RAM分块参数
#define DATA_FLASH_BLOCK_PARA      0x07     ///< DATA FALSH分块参数
#define APP_HASH_PARA   0x08                ///< APP哈希参数


#define PARA_ATTRI_CODE_MIN   SYS_HARD_PARA         ///< 系统参数类最小值
#define PARA_ATTRI_CODE_MAX   APP_HASH_PARA         ///< 系统参数类最大值

#define SYS_PARA_TYPE_NUM   APP_HASH_PARA          ///< 系统参数种类个数

/* 判定是否是参数特征码 */
#if (PARA_ATTRI_CODE_MIN > 0)
#define IS_PARA_ATTRI_CODE(Type)   ((Type >= PARA_ATTRI_CODE_MIN) && (Type <= PARA_ATTRI_CODE_MAX) && (Type != APP_INFO))
#else
#define IS_PARA_ATTRI_CODE(Type)   (Type <= PARA_ATTRI_CODE_MAX && (Type != APP_INFO))
#endif




/*****************************系统参数格式  定义****************************/
#define PARA_HEAD_LEN       1         ///< 系统参数格式头 长度
#define PARA_LEN_LEN        2         ///< 系统参数格式参数长度 长度
#define PARA_ATTRI_LEN      1         ///< 系统参数格式参数特征码 长度
#define PARA_CS_LEN         2         ///< 系统参数格式参数校验 长度
#define PARA_TAIL_LEN       1         ///< 系统参数格式参数尾   长度
#define PARA_HEAD           0x68      ///< 系统参数格式头
#define PARA_TAIL           0x16      ///< 系统参数格式尾






/**************************数据类型定义****************************/
//#pragma pack(1)
/// 系统参数格式类型
typedef struct
{
  uint8_t Head;                 ///< 参数格式头
  
  uint16_t Len;                 ///< 参数长度
  uint8_t Attri;
  void *ParaData;               ///< 参数内容的指针
  
  uint16_t Cs;                  ///< CRC校验
  uint8_t Tail;                 ///< 参数格式尾
  
}S_SysPara_Format;
//#pragma pack()




EXT void *Inos_Para_Read(uint8_t AttriCode);       ///< 系统参数读取
EXT void *Inos_Para_App_Info_Read(uint8_t AppInfoNo); ///< 读取第 N个 APP信息块读取
EXT void *Inos_AppInfo_Read(uint16_t AppType);            ///< 读取一个指定的类别APP信息块，返回参数块中LEN的位置



#ifdef __cplusplus
}
#endif /* __cplusplus */



#endif    /*INOS_PARA_API_H*/








