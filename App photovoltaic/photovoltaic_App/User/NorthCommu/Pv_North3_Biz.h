#ifndef PV_NORTH3_BIZ_H
#define PV_NORTH3_BIZ_H

#include "Pv_North3_Types.h"

/*
 * 文件作用：
 *   北向业务适配层头文件。
 *
 * 对外提供：
 *   1. 业务请求投递接口。
 *   2. 业务响应等待接口。
 *   3. 645/698 主流程入口。
 *   4. APP 主循环处理入口。
 *
 * 使用建议：
 *   上层如果已经拿到完整 645 帧，调用 Pv_North3_Biz_Process_645_Frame()。
 *   上层如果想直接处理 APP 消息队列，调用 Pv_North3_Biz_Main_Proc()。
 *
 * 北向业务适配层。
 *
 * 职责：
 *   1. 生成 msg_seq。
 *   2. 把主站请求转换成业务层消息。
 *   3. 主站请求查表后等待业务层响应。
 *   4. 保留业务层消息接收接口，用于主动上报或异步消息。
 *
 * 这一层负责把协议帧层、DI 查表层、消息通道层串起来。
 */

/*
 * 函数功能：
 *   默认业务适配处理函数。
 *
 * 形参说明：
 *   item           DI 查表命中的表项。
 *   req            主站请求上下文。
 *   resp           输出业务层响应消息。
 *   wait_ms        写队列等待时间。
 *
 * 返回值：
 *   大于 0：收到业务层响应；
 *   0：发送失败或等待响应失败。
 */
uint16 Pv_North3_Biz_Default_Handler(const PV_NORTH3_DI_ITEM *item,
                                     const PV_NORTH3_MASTER_REQ_MSG *req,
                                     PV_NORTH3_BIZ_RESP_MSG *resp,
                                     Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   把北向请求转换成业务层消息，并投递到业务层队列。
 *
 * 形参说明：
 *   item           DI 查表命中的表项。
 *   req            主站请求上下文。
 *   resp           输出业务层响应消息。
 *   wait_ms        写队列等待时间。
 *
 * 返回值：
 *   大于 0：业务层响应消息长度；
 *   0：参数错误、发送失败或等待响应失败。
 */
uint16 Pv_North3_Biz_Send_Request(const PV_NORTH3_DI_ITEM *item,
                                  const PV_NORTH3_MASTER_REQ_MSG *req,
                                  PV_NORTH3_BIZ_RESP_MSG *resp,
                                  Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   等待读命令的业务层响应数据。
 *
 * 形参说明：
 *   resp            输出业务层响应消息。
 *   wait_ms         读队列等待时间。
 *
 * 返回值：
 *   大于 0：收到完整响应；
 *   0：失败或超时。
 */
uint16 Pv_North3_Biz_Wait_Response(PV_NORTH3_BIZ_RESP_MSG *resp,
                                   Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   APP 主循环处理函数。
 *
 * 形参说明：
 *   app_wait_ms     接收/发送 APP 消息队列等待时间。
 *   biz_wait_ms     等待业务层读响应的时间。
 *
 * 返回值：
 *   大于 0：本次循环成功发送给主站的应答帧数量；
 *   0：没有收到数据、没有搜到完整帧或没有成功发送应答。
 *
 * 说明：
 *   该函数原样接收 APP 消息，再用 Search_Protocol_Frame 搜 645 帧。
 *   一包 APP 消息里如果有多帧 645，会循环逐帧处理。
 */
/*
 * 推荐主流程：
 *   该函数采用异步方式处理北向业务。
 *   1. 非阻塞接收业务层主动上报或异步消息；
 *   2. 接收通信 APP 转发来的主站报文，解析并查表；
 *   3. 通过发送并等待响应接口取得业务层返回后，应答主站。
 */
uint16 Pv_North3_Biz_Main_Proc(Os_Ums_t app_wait_ms,
                               Os_Ums_t biz_wait_ms);

/*
 * 函数功能：
 *   处理一帧 645 主站请求，输出 645 应答帧。
 *
 * 形参说明：
 *   frame           输入 645 请求帧。
 *   frame_len       请求帧长度。
 *   out_buf         输出 645 应答帧。
 *   out_size        输出缓冲区长度。
 *   wait_ms         队列等待时间。
 *
 * 返回值：
 *   大于 0：应答帧长度；
 *   0：处理失败。
 */
/*
 * 兼容/测试接口：
 *   该函数仍是同步处理一帧 645 的接口。
 *   读命令会在函数内部等待业务层响应，不建议作为最终主循环入口使用。
 *   最终 APP 主循环建议调用 Pv_North3_Biz_Main_Proc()。
 */
uint16 Pv_North3_Biz_Process_645_Frame(const uint8 *frame,
                                       uint16 frame_len,
                                       uint8 *out_buf,
                                       uint16 out_size,
                                       Os_Ums_t wait_ms);

/*
 * 函数功能：
 *   处理一帧 698 主站请求。
 *
 * 形参说明：
 *   frame           输入 698 请求帧。
 *   frame_len       请求帧长度。
 *   out_buf         输出 698 应答帧。
 *   out_size        输出缓冲区长度。
 *   wait_ms         队列等待时间。
 *
 * 返回值：
 *   当前固定返回 0，表示 698 尚未实现。
 */
uint16 Pv_North3_Biz_Process_698_Frame(const uint8 *frame,
                                       uint16 frame_len,
                                       uint8 *out_buf,
                                       uint16 out_size,
                                       Os_Ums_t wait_ms);


//密码判断
uint8 Password_judgment(uint8 *password , uint8 data_len);


#endif
