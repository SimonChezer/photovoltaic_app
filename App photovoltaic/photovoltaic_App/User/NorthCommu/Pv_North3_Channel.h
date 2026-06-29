#ifndef PV_NORTH3_CHANNEL_H
#define PV_NORTH3_CHANNEL_H

#include "Pv_North3_Types.h"

//通道对象地址定义
#define COM_ID_NORTH 0xE601//北向通信任务
#define COM_ID_PVFUN 0xE602//光伏功能任务
#define COM_ID_SOUTH 0xE603//南向设备管理任务

/*
 * 文件作用：
 *   消息通道层头文件。
 *
 * 对外提供：
 *   1. 北向和主站/通信通道之间的 APP 消息收发接口。
 *   2. 北向和业务层之间的任务消息队列收发接口。
 *
 * 消息通道层。
 *
 * 职责：
 *   1. 封装北向层与主站/通信通道之间的 Inos_App_Message_Send/Rec。
 *   2. 封装北向层与业务层之间的 Common_MsgList 发送/接收。
 *   3. 接收时保留 APP 消息原始缓冲区，方便上层 Search_Protocol_Frame 搜帧。
 *   4. 发送时按 Inos_App_Message_Send 要求补目标地址和 4 字节系统消息头。
 */

/*
 * 函数功能：
 *   原样接收普通 APP 消息。
 *
 * 形参说明：
 *   src_addr         输出来源地址，来自原始消息第 0、1 字节；不需要时可传 0。
 *   app_msg_buf      输出原始 APP 消息缓冲区，包含前 4 字节系统消息头。
 *   app_msg_buf_len  app_msg_buf 长度。
 *   wait_ms          接收等待时间。
 *
 * 返回值：
 *   大于等于 0：Inos_App_Message_Rec 返回的原始消息长度；
 *   小于 0：接收失败或参数错误。
 *
 * 说明：
 *   本函数不剥离前 4 字节系统消息头。
 *   上层可直接在完整缓冲区中调用 Search_Protocol_Frame 搜 645 帧。
 */
int16 Pv_North3_Channel_App_Message_Rec(uint16 *src_addr,
                                        uint8 *app_msg_buf,
                                        uint16 app_msg_buf_len,
                                        Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   发送普通 APP 消息，并补 4 字节系统消息头。
 *
 * 形参说明：
 *   dst_addr     目标通信地址。
 *   payload_buf  要发送的消息内容；payload_len 为 0 时可传 0。
 *   payload_len  消息内容长度。
 *   wait_ms      发送等待时间。
 *
 * 返回值：
 *   Inos_App_Message_Send 的返回值；
 *   大于 0 表示成功，小于等于 0 表示失败。
 */
int16 Pv_North3_Channel_App_Message_Send(uint16 dst_addr,
                                         const uint8 *payload_buf,
                                         uint16 payload_len,
                                         Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   向任务消息队列发送消息。
 *
 * 形参说明：
 *   send_buf  待发送消息缓冲区。
 *   send_len  待发送消息长度。
 *   wait_ms   写队列等待时间。
 *
 * 返回值：
 *   send_len：发送成功；
 *   0：参数错误或发送失败。
 */
uint16 Pv_North3_Channel_Task_Send(const void *send_buf,
                                   uint16 send_len,
                                   Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   发送业务请求并等待业务响应。
 */
uint16 Pv_North3_Channel_Task_SendResponse(void *send_resp_buf,
                                           uint16 *send_resp_len,
                                           uint16 max_len,
                                           Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   从任务消息队列接收消息。
 *
 * 形参说明：
 *   rec_buf  接收缓冲区。
 *   rec_len  期望接收长度。
 *   wait_ms  读队列等待时间。
 *
 * 返回值：
 *   大于等于 0：Common_MsgList_Receive 返回的实际接收长度；
 *   小于 0：参数错误或 Common_MsgList_Receive 返回错误。
 */
int16 Pv_North3_Channel_Task_Rec(void *rec_buf,
                                 uint16 rec_len,
                                 Os_Ums_t wait_ms);


//增加645错误应答
void Pv_North3_645_Channel_Send_Err(uint16 dst_addr,
                                   uint8 err_code,
                                   const uint8 *payload_buf,
                                   uint16 payload_len,
                                   Os_Ums_t wait_ms);                           
//北向测试（光伏任务调用）
void test_PV_NorthCommu(void);
#endif
