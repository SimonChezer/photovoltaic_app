#ifndef COM_MSGLIST_H
#define COM_MSGLIST_H

#define COM_MSG_MAX_LANGTH 1024

//通道对象数量
#define COM_ID_NUM 3
//通道对象地址定义
#define COM_ID_NORTH 0xE601//北向通信任务
#define COM_ID_PVFUN 0xE602//光伏功能任务
#define COM_ID_SOUTH 0xE603//南向设备管理任务
#define COM_ID_ERR   0xE6FF//对象地址错误

//消息队列数量
#define COM_MSG_LIST_NUM 4
//消息队列ID定义
#define COM_MSG_LIST_N_PV_ID 0//北向->光伏功能
#define COM_MSG_LIST_PV_N_ID 1//光伏功能->北向
#define COM_MSG_LIST_S_PV_ID 2//南向->光伏功能
#define COM_MSG_LIST_PV_S_ID 3//光伏功能->南向

//消息队列状态定义
#define COM_MSG_SUCCESS     0xE0//成功
#define COM_MSG_FULL_ERR    0xE1//队列已满
#define COM_MSG_SOURCE_ERR  0xE2//源地址错误
#define COM_MSG_TARGET_ERR  0xE3//目标地址错误
#define COM_MSG_INVAILD_ERR 0xE4//无有效队列通道
#define COM_MSG_HANDLE_ERR  0xE5//消息队列句柄错误
#define COM_MSG_BUFFER_ERR  0xE6//消息缓冲区错误
#define COM_MSG_LENGTH_ERR  0xE7//消息缓存长度错误
#define COM_MSG_NULL_ERR    0xE8//消息为空
#define COM_MSG_TASK_ERR    0xE9//当前任务错误
#define COM_MSG_TIMEOUT_ERR 0xEA//超时

////消息结构体定义
typedef struct
{
    uint16 Com_Msg_Len; //消息长度
    uint8* pCom_Msg_Data; //消息数据指针
}Com_Msg_t;

//通道对象列表结构体定义
typedef struct
{
    uint16 Msg_TargetID; //数据源ID
    uint8 Msg_TaskName[20];//任务名称
}Msg_Target_t;

//消息队列列表结构体定义
typedef struct
{
    uint16 Com_Msg_sID; //数据源ID
    uint16 Com_Msg_dID; //数据目标ID
    uint8 Com_MsgList_ID; //消息队列ID
    Os_Message_t h_Msg; //消息队列句柄
    Com_Msg_t Com_Msg; //消息结构体
    char Com_MsgList_Name[20];//消息队列名称
}Com_MsgList_t;

/**
 * @brief  消息队列初始化
 */
void Com_MsgList_Init(void);

/**
 * @brief  消息队列发送（各任务共享调用）
 *
 * 消息队列发送封装接口，根据目标地址自动选择通道，不等待超时
 *
 * @param targetID  目标ID，用于选择消息队列通道
 *                  COM_ID_NORTH 北向通信任务
 *                  COM_ID_PVFUN 光伏功能任务
 *                  COM_ID_SOUTH 南向设备管理任务
 * @param *pSendBuf 发送数据缓存指针
 * @param uSendLen  发送数据长度
 * @return  COM_MSG_SUCCESS     成功
 *          COM_MSG_FULL_ERR    队列已满
 *          COM_MSG_SOURCE_ERR  源地址错误
 *          COM_MSG_TARGET_ERR  目标地址错误
 *          COM_MSG_INVAILD_ERR 无有效队列通道
 *          COM_MSG_HANDLE_ERR  消息队列句柄错误
 *          COM_MSG_BUFFER_ERR  消息缓冲区错误
 *          COM_MSG_LENGTH_ERR  消息缓存长度错误
 *          COM_MSG_NULL_ERR    消息为空
 *          COM_MSG_TASK_ERR    当前任务错误
 *          COM_MSG_TIMEOUT_ERR 超时
 */
uint8 Common_MsgList_Send(uint16 targetID, void* const pSendBuf, uint16 uSendLen);

/**
 * @brief  消息队列接收（各任务共享调用）
 *
 * 消息队列接收封装接口，根据目标地址自动接收，不等待超时
 *
 * @param *sourceID 源ID指针，用于存储接收消息的源地址
 *                  COM_ID_NORTH 北向通信任务
 *                  COM_ID_PVFUN 光伏功能任务
 *                  COM_ID_SOUTH 南向设备管理任务
 * @param *pRevBuf 接收数据缓存指针
 * @param *pRevLen  接收数据长度指针，用于存储实际接收的消息长度
 * @return  COM_MSG_SUCCESS     成功
 *          COM_MSG_FULL_ERR    队列已满
 *          COM_MSG_SOURCE_ERR  源地址错误
 *          COM_MSG_TARGET_ERR  目标地址错误
 *          COM_MSG_INVAILD_ERR 无有效队列通道
 *          COM_MSG_HANDLE_ERR  消息队列句柄错误
 *          COM_MSG_BUFFER_ERR  消息缓冲区错误
 *          COM_MSG_LENGTH_ERR  消息缓存长度错误
 *          COM_MSG_NULL_ERR    消息为空
 *          COM_MSG_TASK_ERR    当前任务错误
 *          COM_MSG_TIMEOUT_ERR 超时
 */
uint8 Common_MsgList_Receive(uint16* sourceID, void* const pRevBuf, uint16* pRevLen, uint16 uMaxLen);

/**
 * @brief  消息队列发送响应（各任务共享调用）
 *
 * 消息队列发送并等待响应封装接口，根据源地址和目标地址自动选择通道，响应等待超时
 *
 * @param sourceID  源ID，用于选择消息队列通道
 * @param targetID  目标ID，用于选择消息队列通道
 *                  COM_ID_NORTH 北向通信任务
 *                  COM_ID_PVFUN 光伏功能任务
 *                  COM_ID_SOUTH 南向设备管理任务
 * @param *pSendRevBuf 发送数据缓存指针
 * @param *pSendRevLen  发送数据长度指针，用于存储实际发送的消息长度
 * @param uMaxLen  发送数据缓存最大长度
 * @param uTimeoutMs  超时时间，单位毫秒
 * @return  COM_MSG_SUCCESS     成功
 *          COM_MSG_FULL_ERR    队列已满
 *          COM_MSG_SOURCE_ERR  源地址错误
 *          COM_MSG_TARGET_ERR  目标地址错误
 *          COM_MSG_INVAILD_ERR 无有效队列通道
 *          COM_MSG_HANDLE_ERR  消息队列句柄错误
 *          COM_MSG_BUFFER_ERR  消息缓冲区错误
 *          COM_MSG_LENGTH_ERR  消息缓存长度错误
 *          COM_MSG_NULL_ERR    消息为空
 *          COM_MSG_TASK_ERR    当前任务错误
 *          COM_MSG_TIMEOUT_ERR 超时
 */
uint8 Common_MsgList_SendResponse(uint16 sourceID, uint16 targetID, void* const pSendRevBuf, uint16* pSendRevLen, uint16 uMaxLen, uint16 uTimeoutMs);


/*=================================测试用接口=================================*/
//消息队列测试（北向任务调用）
void test_N_MsgList(void); 
//消息队列测试（光伏功能任务调用）
void test_PV_MsgList(void);
//消息队列测试（南向任务调用）
void test_S_MsgList(void);
/*=================================测试用接口=================================*/

#endif /* COM_MSGLIST_H */