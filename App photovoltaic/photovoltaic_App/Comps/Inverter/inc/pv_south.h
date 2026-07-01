#ifndef INOS_PV_SOUTH_H
#define INOS_PV_SOUTH_H

#include "main.h"
#include <stddef.h>

/** @brief 厂家ID定义 */
#define PV_SOUTH_ID_INVALID   0       ///< 无效ID
#define PV_SOUTH_ID_JINLANG   1       ///< 锦浪
#define PV_SOUTH_ID_HUAWEI    2       ///< 华为
#define PV_SOUTH_ID_SUNGROW   3       ///< 阳光电源
#define PV_SOUTH_ID_GOODWE    4       ///< 固德威
#define PV_SOUTH_ID_MAX       8       ///< 最大支持厂家数(按需扩展)

/** @brief Modbus接收缓冲区大小 */
#define PV_SOUTH_RX_BUF_SIZE  256

/** @brief Modbus发送默认设备地址 */
#define PV_SOUTH_DEV_ADDR     0x01

/*============================================================================
 *  Modbus状态机配置参数 (可按需调整)
 *============================================================================*/
/** @brief 状态机轮询间隔(ms) */
#ifndef PV_SOUTH_POLL_INTERVAL_MS
#define PV_SOUTH_POLL_INTERVAL_MS       300u
#endif
/** @brief 应答超时时间(ms) */
#ifndef PV_SOUTH_RX_TIMEOUT_MS
#define PV_SOUTH_RX_TIMEOUT_MS          2000u
#endif
/** @brief 命令间隔(ms),等待设备处理 */
#ifndef PV_SOUTH_CMD_GAP_MS
#define PV_SOUTH_CMD_GAP_MS             200u
#endif
/** @brief 抄读周期间隔(ms),一轮抄完后等待下一轮 */
#ifndef PV_SOUTH_CYCLE_INTERVAL_MS
#define PV_SOUTH_CYCLE_INTERVAL_MS      1000u
#endif
/** @brief 单条命令最大重试次数(含首次) */
#ifndef PV_SOUTH_MAX_RETRY
#define PV_SOUTH_MAX_RETRY              3u
#endif
/** @brief 设置指令应答超时时间(ms) */
#ifndef PV_SOUTH_SET_RX_TIMEOUT_MS
#define PV_SOUTH_SET_RX_TIMEOUT_MS      3000u
#endif
/** @brief 设置指令最大重试次数(含首次) */
#ifndef PV_SOUTH_SET_MAX_RETRY
#define PV_SOUTH_SET_MAX_RETRY          3u
#endif

#define POW10_1  10LL
#define POW10_2  100LL
#define POW10_3  1000LL
#define POW10_4  10000LL
#define POW10_5  100000LL

// 有符号版本（返回 int16 / int32）
#define SCALE_I16(val, exp)  ((int16)(((int64)(val)) * POW10_##exp))
#define SCALE_I32(val, exp)  ((int32)(((int64)(val)) * POW10_##exp))

// 无符号版本（返回 uint16 / uint32）
#define SCALE_U16(val, exp)  ((uint16)(((uint32)(val)) * POW10_##exp))
#define SCALE_U32(val, exp)  ((uint32)(((uint64)(val)) * POW10_##exp))

/*============================================================================
 *  Modbus数据提取宏 (按大端序从缓冲区提取数据)
 *  新厂家移植时只需选择 LE(低字在前) 或 BE(高字在前) 即可
 *============================================================================*/
/** @brief 从缓冲区提取16位(大端序: 高字节在前) */
#define MODBUS_GET_WORD(pBuf, off) \
  ((uint16)(((uint16)(pBuf)[(off)] << 8) | (uint16)(pBuf)[(off) + 1]))

/** @brief 低字在前(Sungrow等): pBuf[off..off+1]=低16位, pBuf[off+2..off+3]=高16位 */
#define MODBUS_S32_LE(pBuf, off) \
  ((int32)(((uint32)MODBUS_GET_WORD(pBuf, (off) + 2) << 16) | \
           (uint32)MODBUS_GET_WORD(pBuf, off)))

#define MODBUS_U32_LE(pBuf, off) \
  ((uint32)(((uint32)MODBUS_GET_WORD(pBuf, (off) + 2) << 16) | \
            (uint32)MODBUS_GET_WORD(pBuf, off)))

/** @brief 高字在前(锦浪等): pBuf[off..off+1]=高16位, pBuf[off+2..off+3]=低16位 */
#define MODBUS_S32_BE(pBuf, off) \
  ((int32)(((uint32)MODBUS_GET_WORD(pBuf, off) << 16) | \
           (uint32)MODBUS_GET_WORD(pBuf, (off) + 2)))

#define MODBUS_U32_BE(pBuf, off) \
  ((uint32)(((uint32)MODBUS_GET_WORD(pBuf, off) << 16) | \
            (uint32)MODBUS_GET_WORD(pBuf, (off) + 2)))

/*============================================================================
 *  逆变器数据结构 (存放解析后的数据)
 *  根据光伏逆变器Modbus寄存器定义,后期按需增减字段
 *  数据来源: 光伏逆变器1所有变量的数据块
 *============================================================================*/
typedef struct {
  /* 交流侧 - 电压 (单位:0.1V,解析后原始值) */
  uint16 uPhaseA;                     ///< 光伏逆变器1的A相电压
  uint16 uPhaseB;                     ///< 光伏逆变器1的B相电压
  uint16 uPhaseC;                     ///< 光伏逆变器1的C相电压

  /* 交流侧 - 电流 (单位:0.01A 或按协议) */
  uint16 iPhaseA;                     ///< 光伏逆变器1的A相电流
  uint16 iPhaseB;                     ///< 光伏逆变器1的B相电流
  uint16 iPhaseC;                     ///< 光伏逆变器1的C相电流

  /* 有功功率 */
  int32 totalActivePower;             ///< 光伏逆变器1的瞬时总有功功率
  int32 activePowerA;                 ///< 光伏逆变器1的瞬时A有功功率
  int32 activePowerB;                 ///< 光伏逆变器1的瞬时B有功功率
  int32 activePowerC;                 ///< 光伏逆变器1的瞬时C有功功率

  /* 无功功率 */
  int32 totalReactivePower;           ///< 光伏逆变器1的瞬时总无功功率
  int32 reactivePowerA;               ///< 光伏逆变器1的瞬时A无功功率
  int32 reactivePowerB;               ///< 光伏逆变器1的瞬时B无功功率
  int32 reactivePowerC;               ///< 光伏逆变器1的瞬时C无功功率

  /* 功率因数 */
  int16 totalPowerFactor;             ///< 光伏逆变器1的总功率因数
  int16 powerFactorA;                 ///< 光伏逆变器1的A功率因数
  int16 powerFactorB;                 ///< 光伏逆变器1的B功率因数
  int16 powerFactorC;                 ///< 光伏逆变器1的C功率因数

  /* 发电量 */
  uint16 todayEnergy;                  ///< 光伏逆变器1的日发电量
  uint32 totalEnergy;                  ///< 光伏逆变器1的总发电量
  
  /* 保留字段,后期按需扩展 */
  uint16 reserved[8];                 ///< 预留扩展
} PvInverterData_t;

/*============================================================================
 *  Modbus抄读命令表结构
 *  每条记录描述一个寄存器的读取参数和解析后的存储位置
 *============================================================================*/
/** @brief Modbus数据解析类型 */
typedef enum {
  PV_PARSE_TYPE_UINT16 = 0,           ///< 直接uint16
  PV_PARSE_TYPE_BCD16,                ///< 16位BCD码转uint16
  PV_PARSE_TYPE_UINT32_H,             ///< uint32高位(配合下一条)
  PV_PARSE_TYPE_UINT32_L,             ///< uint32低位
  PV_PARSE_TYPE_UINT16_N,             ///< 连续N个uint16(按byteCount自动填充)
  PV_PARSE_TYPE_S16,                  ///< 有符号16位(高字节在前)
  PV_PARSE_TYPE_S32_LE,               ///< 有符号32位(低字在前,如Sungrow)
  PV_PARSE_TYPE_S32_BE,               ///< 有符号32位(高字在前,如锦浪)
  PV_PARSE_TYPE_U32_LE,               ///< 无符号32位(低字在前,如Sungrow)
  PV_PARSE_TYPE_U32_BE,               ///< 无符号32位(高字在前,如锦浪)
} PvParseType_e;

/** @brief Modbus抄读命令表条目 */
typedef struct {
  uint16 regAddr;                     ///< 寄存器起始地址
  uint16 regCount;                    ///< 寄存器个数
  uint8  funcCode;                    ///< Modbus功能码(0x03=读保持寄存器, 0x04=读输入寄存器)
  PvParseType_e parseType;            ///< 解析类型
  uint16 dataOffset;                  ///< 存储偏移(字节偏移, offsetof)
} PvModbusCmdEntry_t;

/*============================================================================
 *  设置指令结果结构体
 *  用于存储设置指令(如0x06/0x10)发送后的应答结果
 *============================================================================*/
/** @brief 设置指令结果 */
typedef struct {
  uint8  devAddr;                     ///< 设备地址
  uint8  funcCode;                    ///< 功能码(0x06/0x10等)
  uint16 regAddr;                     ///< 寄存器地址
  uint16 regData;                     ///< 写入的数据值(功能码0x06时有效)
  uint8  response[8];                 ///< 原始应答帧(最多8字节)
  uint16 responseLen;                 ///< 应答帧实际长度
  Os_Ubool_t success;                 ///< 是否设置成功
  uint8  retryUsed;                   ///< 实际使用的重试次数
} PvSouth_SetResult_t;

/*============================================================================
 *  厂家驱动接口结构体
 *============================================================================*/
/** @brief 厂家驱动接口结构体
 *  所有厂家通过实现此结构体注册自己的函数集合
 */
typedef struct {
    uint16 id;                          ///< 厂家ID
    const char *name;                   ///< 厂家名称
    void (*Init)(void);                 ///< 初始化
    void (*ReadData)(uint8 *pData, uint16 len);  ///< 数据抄读(Modbus RTU组帧并发送)
    /** @brief 解析485接收的Modbus RTU应答帧,并按命令表存入数据结构
     *  @param[in]  pRxBuf    - 接收到的原始数据
     *  @param[in]  rxLen     - 接收数据长度
     *  @param[out] pData     - 解析后的逆变器数据结构
     *  @param[in]  pCmdEntry - 当前命令表条目(用于按dataOffset存储)
     *  @return Os_Ubool_t - INOS_TRUE:解析成功, INOS_FALSE:失败
     */
    Os_Ubool_t (*ParseResponse)(uint8 *pRxBuf, uint16 rxLen, PvInverterData_t *pData, const PvModbusCmdEntry_t *pCmdEntry);
    /** @brief 获取厂家命令表
     *  @param[out] pCmdNum - 返回命令条目数量
     *  @return const PvModbusCmdEntry_t* - 命令表指针
     */
    const PvModbusCmdEntry_t *(*GetCmdTable)(uint16 *pCmdNum);
    /** @brief 组装设置指令Modbus RTU帧(含CRC)
     *  不同厂家的设置帧格式可能不同,由各厂家自行实现
     *  @param[in]  funcCode - 功能码(0x06/0x10等)
     *  @param[in]  regAddr  - 寄存器地址
     *  @param[in]  pRegData - 写入数据数组(0x06时为单个元素,0x10时为多个元素)
     *  @param[in]  regCount - 寄存器个数(0x06时为1,0x10时为N)
     *  @param[out] pTxBuf   - 输出缓冲区(含CRC的完整帧)
     *  @param[in]  bufSize  - 缓冲区大小
     *  @return uint16 - 完整帧长度(含CRC), 0表示失败/不支持
     */
    uint16 (*BuildSetFrame)(uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount, uint8 *pTxBuf, uint16 bufSize);
} PvSouth_Driver_t;

/*============================================================================
 *  全局逆变器数据访问
 *============================================================================*/
/** @brief 获取当前逆变器数据指针(只读)
 *  @return const PvInverterData_t* - 数据指针
 */
const PvInverterData_t *PvSouth_GetInverterData(void);

/** @brief 获取当前逆变器数据指针(可读写,用于解析写入)
 *  @return PvInverterData_t* - 数据指针
 */
PvInverterData_t *PvSouth_GetInverterDataRW(void);

/*============================================================================
 *  API函数声明
 *============================================================================*/
/** @brief 注册厂家驱动
 *  @param[in] driver - 指向静态驱动结构体的指针(不可为NULL)
 */
void PvSouth_RegisterDriver(PvSouth_Driver_t *driver);

/** @brief 设置当前厂家ID并自动重新初始化
 *  @param[in] id - 厂家ID
 *  @return Os_Ubool_t - INOS_TRUE:切换成功, INOS_FALSE:ID无效或未注册
 */
Os_Ubool_t PvSouth_SetId(uint16 id);

/** @brief 获取当前厂家ID
 *  @return uint16 - 当前厂家ID
 */
uint16 PvSouth_GetId(void);

/** @brief 获取当前厂家名称
 *  @return const char* - 厂家名称字符串, 未选择时返回"NONE"
 */
const char *PvSouth_GetName(void);

/** @brief 设置Modbus从机地址(在当前命令应答完成后生效,不打断状态机)
 *  @param[in] addr - 新的从机地址(1~247)
 */
void PvSouth_SetDevAddr(uint8 addr);

/** @brief 获取当前Modbus从机地址
 *  @return uint8 - 当前从机地址
 */
uint8 PvSouth_GetDevAddr(void);

/** @brief PvSouth模块初始化(使用当前已设置的ID)
 */
void PvSouth_Init(void);

/** @brief 统一数据抄读接口(自动调用当前厂家的ReadData)
 *  @param[in] pData - 不含CRC的数据帧
 *  @param[in] len   - 数据帧长度(不含CRC)
 */
void PvSouth_ReadData(uint8 *pData, uint16 len);

/** @brief 统一应答帧解析接口
 *  @param[in]  pRxBuf    - 接收到的原始数据
 *  @param[in]  rxLen     - 接收数据长度
 *  @param[in]  pCmdEntry - 当前命令表条目(用于按dataOffset存储)
 *  @return Os_Ubool_t - INOS_TRUE:解析成功, INOS_FALSE:失败
 */
Os_Ubool_t PvSouth_ParseResponse(uint8 *pRxBuf, uint16 rxLen, const PvModbusCmdEntry_t *pCmdEntry);

/** @brief 统一485接收接口(等待应答帧)
 *  @param[out] pRxBuf  - 接收缓冲区
 *  @param[in]  bufSize - 缓冲区大小
 *  @param[in]  timeoutMs - 超时时间(ms)
 *  @return int16 - >=0:接收到的数据长度, -1:超时, -2:接收错误
 */
int16 PvSouth_WaitResponse(uint8 *pRxBuf, uint16 bufSize, uint32 timeoutMs);

/** @brief 获取当前厂家命令表
 *  @param[out] pCmdNum - 返回命令条目数量
 *  @return const PvModbusCmdEntry_t* - 命令表指针,无则返回NULL
 */
const PvModbusCmdEntry_t *PvSouth_GetCmdTable(uint16 *pCmdNum);

/** @brief 按寄存器地址查找命令表条目(用于UINT16_N回退路径自动判断端序)
 *  @param[in] regAddr - 寄存器地址
 *  @return const PvModbusCmdEntry_t* - 找到的条目指针,未找到返回NULL
 */
const PvModbusCmdEntry_t *PvSouth_FindCmdEntryByRegAddr(uint16 regAddr);

/** @brief 统一设置帧组装接口(自动调用当前厂家的BuildSetFrame)
 *  @param[in]  funcCode - 功能码(0x06/0x10等)
 *  @param[in]  regAddr  - 寄存器地址
 *  @param[in]  pRegData - 写入数据数组(0x06时为单个元素,0x10时为多个元素)
 *  @param[in]  regCount - 寄存器个数(0x06时为1,0x10时为N)
 *  @param[out] pTxBuf   - 输出缓冲区(含CRC的完整帧)
 *  @param[in]  bufSize  - 缓冲区大小
 *  @return uint16 - 完整帧长度(含CRC), 0表示失败/不支持
 */
uint16 PvSouth_BuildSetFrame(uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount, uint8 *pTxBuf, uint16 bufSize);

/** @brief CRC-16 Modbus 查表校验
 *  @param[in] pData - 数据缓冲区
 *  @param[in] len   - 数据长度
 *  @return uint16 - CRC-16校验值(小端序低字节在前)
 */
uint16 PvSouth_Crc16Modbus(const uint8 *pData, uint16 len);

/*============================================================================
 *  Modbus状态机接口
 *============================================================================*/
/** @brief Modbus状态机状态枚举 */
typedef enum {
  PV_SOUTH_STATE_IDLE = 0,      /**< 空闲,等待下一轮抄读周期 */
  PV_SOUTH_STATE_SEND,          /**< 发送当前命令 */
  PV_SOUTH_STATE_WAIT_RX,       /**< 等待应答(非阻塞轮询) */
  PV_SOUTH_STATE_PARSE,         /**< 解析应答帧 */
  PV_SOUTH_STATE_NEXT_CMD,      /**< 切换到下一条命令 */
  PV_SOUTH_STATE_SET_SEND,      /**< 设置指令: 组帧并发送 */
  PV_SOUTH_STATE_SET_WAIT_RX,   /**< 设置指令: 等待应答 */
} PvSouth_PollState_e;

/** @brief Modbus状态机控制块 */
typedef struct {
  /* --- 抄读调度字段 --- */
  PvSouth_PollState_e state;            /**< 当前状态 */
  uint16 cmdIdx;                        /**< 当前命令索引 */
  uint16 cmdNum;                        /**< 命令总数 */
  uint8  retryCount;                    /**< 当前命令已重试次数 */
  uint64 stateTimerMs;                  /**< 状态计时器(超时判断) */
  uint64 cycleTimerMs;                  /**< 抄读周期计时器 */
  uint8  txBuf[64];                     /**< 发送缓冲区 */
  uint8  rxBuf[PV_SOUTH_RX_BUF_SIZE];  /**< 接收缓冲区 */
  int16  rxLen;                         /**< 接收数据长度 */
  uint16 txFrameLen;                    /**< 最近一次发送的完整帧长度(含CRC,用于RS485回声检测) */
  const PvModbusCmdEntry_t *pCmdTable;  /**< 命令表指针 */
  uint8  cycleCompleteFlag;             /**< 一轮抄读完成标志: 0=无, 1=刚完成(由PvSouth_IsCycleComplete检查并清除) */

  /* --- 设置指令字段 --- */
  uint8  setPending;                    /**< 设置指令待处理标志: 0=无, 1=有待发送 */
  uint8  setFuncCode;                   /**< 设置功能码(0x06/0x10) */
  uint16 setRegAddr;                    /**< 设置寄存器地址 */
  uint16 setRegData;                    /**< 设置写入数据(功能码0x06时使用,兼容旧接口) */
  uint16 setRegDataBuf[16];             /**< 设置写入数据缓冲区(功能码0x10时使用) */
  uint16 setRegCount;                   /**< 设置寄存器个数(0x06时为1,0x10时为N) */
  uint16 setFrameLen;                   /**< 设置帧长度(由BuildSetFrame填充) */
  uint8  setRetryCount;                 /**< 设置指令重试计数 */
  PvSouth_PollState_e savedState;       /**< 进入设置前保存的状态 */
  uint16 savedCmdIdx;                   /**< 进入设置前保存的命令索引 */
  uint8  savedRetryCount;               /**< 进入设置前保存的重试次数 */
  PvSouth_SetResult_t setResult;        /**< 设置指令结果 */
} PvSouth_PollCtrl_t;

/** @brief 初始化Modbus状态机
 *  @param[out] pCtrl - 状态机控制块(由调用者分配)
 */
void PvSouth_PollInit(PvSouth_PollCtrl_t *pCtrl);

/** @brief Modbus状态机单次调度(需周期性调用,间隔=PV_SOUTH_POLL_INTERVAL_MS)
 *  @param[in,out] pCtrl - 状态机控制块
 */
void PvSouth_PollProcess(PvSouth_PollCtrl_t *pCtrl);

/*============================================================================
 *  设置指令接口
 *============================================================================*/
/** @brief 提交一条设置指令(可在任意时刻调用,状态机会在合适的时机执行)
 *  功能码0x06: 向设备写入单个寄存器
 *  @param[in,out] pCtrl     - 状态机控制块
 *  @param[in]     funcCode  - Modbus功能码(0x06=写单寄存器, 0x10=写多寄存器)
 *  @param[in]     regAddr   - 目标寄存器地址(如0x0BEA)
 *  @param[in]     pRegData  - 写入数据数组(0x06时为单个元素,0x10时为多个元素)
 *  @param[in]     regCount  - 寄存器个数(0x06时为1,0x10时为N)
 *  @return Os_Ubool_t - INOS_TRUE:已提交, INOS_FALSE:已有设置指令在处理中
 */
Os_Ubool_t PvSouth_SubmitSetCmd(PvSouth_PollCtrl_t *pCtrl, uint8 funcCode, uint16 regAddr, const uint16 *pRegData, uint16 regCount);

/** @brief 获取最近一次设置指令的结果
 *  @param[in]  pCtrl - 状态机控制块
 *  @return const PvSouth_SetResult_t* - 结果指针
 */
const PvSouth_SetResult_t *PvSouth_GetSetResult(const PvSouth_PollCtrl_t *pCtrl);

/** @brief 从设置状态恢复到之前的抄读状态
 *  @param[in,out] pCtrl - 状态机控制块
 */
void PvSouth_RestoreFromSet(PvSouth_PollCtrl_t *pCtrl);

/** @brief 检查一轮抄读是否刚完成(检查后自动清除标志)
 *  @param[in] pCtrl - 状态机控制块
 *  @return Os_Ubool_t - INOS_TRUE=一轮刚完成, INOS_FALSE=未完成
 */
Os_Ubool_t PvSouth_IsCycleComplete(PvSouth_PollCtrl_t *pCtrl);
#endif
