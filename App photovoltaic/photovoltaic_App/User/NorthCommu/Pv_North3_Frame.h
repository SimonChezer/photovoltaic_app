#ifndef PV_NORTH3_FRAME_H
#define PV_NORTH3_FRAME_H

#include "Pv_North3_Types.h"

/*
 * 文件作用：
 *   协议帧层头文件。
 *
 * 对外提供：
 *   1. 645 请求帧解析接口。
 *   2. 645 应答帧组帧接口。
 *   3. 698 帧处理占位接口。
 *
 * 协议帧层。
 *
 * 职责：
 *   1. 解析主站 645 帧。
 *   2. 处理 645 数据域 +0x33/-0x33。
 *   3. 处理 DI0~DI3 与 uint32 DI 的字节序转换。
 *   4. 校验设置命令默认密码。
 *   5. 根据业务层数据组 645 应答帧。
 *
 * 这一层不负责查表，也不负责给业务层发消息。
 */

/*
 * 函数功能：
 *   校验并解析一帧 645 主站请求。
 *
 * 形参说明：
 *   frame      输入完整 645 请求帧。
 *   frame_len  请求帧长度。
 *   req        输出主站请求上下文。
 *
 * 返回值：
 *   PV_NORTH3_OK：解析成功；
 *   其它 PV_NORTH3_ERR_xxx：解析失败。
 */
uint16 Pv_North3_Frame_Parse_645(const uint8 *frame,
                                 uint16 frame_len,
                                 PV_NORTH3_MASTER_REQ_MSG *req);

/*
 * 函数功能：
 *   根据原主站请求和业务层数据组 645 应答帧。
 *
 * 形参说明：
 *   req       原主站请求上下文。
 *   resp      业务层响应消息。
 *   out_buf   输出完整 645 应答帧。
 *   out_size  输出缓冲区长度。
 *
 * 返回值：
 *   大于 0：应答帧长度；
 *   0：组帧失败。
 */
uint16 Pv_North3_Frame_Build_645_Response(const PV_NORTH3_MASTER_REQ_MSG *req,
                                          const PV_NORTH3_BIZ_RESP_MSG *resp,
                                          uint8 *out_buf,
                                          uint16 out_size);

/*
 * 函数功能：
 *   698 协议帧处理入口。
 *
 * 形参说明：
 *   frame      输入完整 698 请求帧。
 *   frame_len  请求帧长度。
 *   out_buf    输出 698 应答帧。
 *   out_size   输出缓冲区长度。
 *
 * 返回值：
 *   当前固定返回 0，表示 698 尚未实现。
 */
uint16 Pv_North3_Frame_Process_698(const uint8 *frame,
                                   uint16 frame_len,
                                   uint8 *out_buf,
                                   uint16 out_size);




//异常构建645错误帧
uint16 Pv_North3_Frame_Build_645_Error_Response(const uint8 addr[6],
                                                uint8 req_ctrl,
                                                uint8 err,
                                                uint8 *out_buf,
                                                uint16 out_size);

#endif
