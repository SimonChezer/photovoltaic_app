#include "Pv_North3_Frame.h"
#include <string.h>

/*
 * 文件作用：
 *   协议帧层实现文件。
 *
 * 本文件负责：
 *   1. 校验并解析 645 主站请求帧。
 *   2. 处理 645 数据域 +0x33/-0x33。
 *   3. 处理 645 DI 字节序 DI0~DI3 与 uint32 DI 的互转。
 *   4. 校验写/设置/调控命令里的默认密码。
 *   5. 根据业务层返回的数据组 645 应答帧。
 *
 * 本文件不负责：
 *   1. DI 是否支持的查表判断。
 *   2. 给业务层发消息或收消息。
 *   3. 业务命令含义解释。
 */

/*
 * 函数功能：
 *   根据 645 请求控制码生成正常应答控制码。
 *
 * 形参说明：
 *   req_ctrl  主站请求控制码，例如 C_READ_DATA、C_SET_DATA。
 *   has_more  是否还有后续数据帧；0 表示没有，非 0 表示还有。
 *
 * 返回值：
 *   对应的 645 正常应答控制码。
 *
 * 说明：
 *   本函数只生成正常应答控制码。
 *   本项目约定：业务层读不到设备时返回全 0 数据，北向层仍按正常读应答返回。
 */
uint8 Pv_North3_Frame_Get_645_Response_Ctrl(uint8 req_ctrl, uint8 has_more)
{
    if(req_ctrl == C_SET_FOLLOW_DATA)
    {
        return C_SET_FOLLOW_DATA_RES_90;
    }

    if(req_ctrl == C_SET_DATA)
    {
        return C_SET_DATA_RES_94;
    }

    if(req_ctrl == C_READ_FOLLOW_DATA)
    {
        return (has_more != 0u) ? C_READ_DATA_RES_B2 : C_READ_DATA_RES_92;
    }

    return (has_more != 0u) ? C_READ_DATA_RES_B1 : C_READ_DATA_RES_91;
}

/*
 * 函数功能：
 *   从 645 数据域 DI0~DI3 读取成程序内部 uint32 DI。
 *
 * 形参说明：
 *   data_buf  指向已经执行 Sub_33 后的数据域首地址，至少 4 字节。
 *
 * 返回值：
 *   程序内部统一使用的 uint32 DI，例如 0x02E60101。
 *
 * 字节序说明：
 *   645 数据域中的 DI 传输顺序是 DI0、DI1、DI2、DI3。
 *   程序内部为了便于和宏定义比较，统一还原为 DI3 DI2 DI1 DI0 的 uint32 写法。
 */
uint32 Pv_North3_Frame_Read_DI_From_645(const uint8 *data_buf)
{
    return ((uint32)data_buf[3] << 24) |
           ((uint32)data_buf[2] << 16) |
           ((uint32)data_buf[1] << 8)  |
           ((uint32)data_buf[0]);
}

/*
 * 函数功能：
 *   把程序内部 uint32 DI 写回 645 数据域 DI0~DI3。
 *
 * 形参说明：
 *   data_buf  输出缓冲区，至少 4 字节。
 *   data_id   程序内部 uint32 DI，例如 0x02E60101。
 *
 * 返回值：
 *   无。
 *
 * 说明：
 *   本函数只负责 DI 字节序转换。
 *   后续 DLT645_Data_Pack 会负责把整个数据域每字节 +0x33。
 */
static void Pv_North3_Frame_Write_DI_To_645(uint8 *data_buf, uint32 data_id)
{
    data_buf[0] = (uint8)(data_id & 0xFFu);
    data_buf[1] = (uint8)((data_id >> 8) & 0xFFu);
    data_buf[2] = (uint8)((data_id >> 16) & 0xFFu);
    data_buf[3] = (uint8)((data_id >> 24) & 0xFFu);
}

/*
 * 函数功能：
 *   校验设置/写命令携带的 4 字节密码是否等于默认密码。
 *
 * 形参说明：
 *   password  指向已经执行 Sub_33 后的 4 字节密码字段。
 *
 * 返回值：
 *   1：密码等于 PV_NORTH3_WRITE_PASSWORD_DEFAULT；
 *   0：password 为空或密码不匹配。
 *
 * 说明：
 *   当前默认密码为 PV_NORTH3_WRITE_PASSWORD_DEFAULT，即 8字节0。
 *   密码只在北向协议层校验，不会下发给业务层。
 */
static uint8 Pv_North3_Frame_Is_Default_Write_Password(const uint8 *password)
{
    uint64 password_value;

    if(password == 0)
    {
        return 0u;
    }

    password_value = ((uint64)password[7] << 56) |
                     ((uint64)password[6] << 48) |
                     ((uint64)password[5] << 40) |   
                     ((uint64)password[4] << 32) |
                     ((uint64)password[3] << 24) |
                     ((uint64)password[2] << 16) |
                     ((uint64)password[1] << 8)  |
                     ((uint64)password[0]);

    return (password_value == PV_NORTH3_WRITE_PASSWORD_OPERATOR_DEFAULT) ? 1u : 0u;
}

/*
 * 函数功能：
 *   校验并解析一帧 645 主站请求。
 *
 * 形参说明：
 *   frame      主站发来的完整 645 请求帧。
 *   frame_len  645 请求帧长度。
 *   req        输出解析结果，保存北向层后续查表、发业务消息、组应答所需的上下文。
 *
 * 返回值：
 *   PV_NORTH3_OK：解析成功；
 *   PV_NORTH3_ERR_PARAM：入参为空或长度超出 645 单帧长度范围；
 *   PV_NORTH3_ERR_FRAME：帧格式错误、数据域长度错误、读后续格式错误或密码错误。
 *
 * 解析内容：
 *   1. 调用 Check_Frame_Format 校验帧头、长度、校验和、结束符。
 *   2. 复制 645 数据域并调用 Sub_33，把线上 +0x33 的数据还原。
 *   3. 将 DI0~DI3 逆序还原成 uint32 data_id。
 *   4. 设置/写命令校验 4 字节默认密码。
 *   5. 保存 DI 后面的 payload，供业务适配层剥离密码并下发写入值。
 */
uint16 Pv_North3_Frame_Parse_645(const uint8 *frame,
                                 uint16 frame_len,
                                 PV_NORTH3_MASTER_REQ_MSG *req)
{
    uint8 data_len;
    uint8 data_buf[PV_NORTH3_MAX_PAYLOAD_LEN + 5u];

    if((frame == 0) || (req == 0) || (frame_len > 255u))
    {
        return PV_NORTH3_ERR_PARAM;
    }

    if(Check_Frame_Format((uint8 *)frame, (uint8)frame_len) == 0u)
    {
        return PV_NORTH3_ERR_FRAME;
    }

    data_len = frame[9];
    if((data_len < 4u) || (data_len > sizeof(data_buf)))
    {
        return PV_NORTH3_ERR_FRAME;
    }

    if((frame[8] == C_READ_FOLLOW_DATA) && (data_len != 5u))
    {
        return PV_NORTH3_ERR_FRAME;
    }

    if(((frame[8] == C_SET_DATA) || (frame[8] == C_SET_FOLLOW_DATA)) &&
       (data_len < (4u + PV_NORTH3_WRITE_AUTH_LEN)+1))
    {
        return PV_NORTH3_ERR_NO_DATA;
    }

    memset(req, 0, sizeof(*req));
    memcpy(req->addr, frame + 1, sizeof(req->addr));
    memcpy(data_buf, frame + 10, data_len);

    Sub_33(data_buf, data_len);

    if(((frame[8] == C_SET_DATA) || (frame[8] == C_SET_FOLLOW_DATA)) &&
       (Pv_North3_Frame_Is_Default_Write_Password(data_buf + 4u) == 0u))
    {
        return PV_NORTH3_ERR_PASSWORD;
    }

    req->protocol = PV_NORTH3_PROTOCOL_645;
    req->ctrl_code = frame[8];
    req->data_id = Pv_North3_Frame_Read_DI_From_645(data_buf);
    req->data_id_mask = req->data_id & PV_NORTH3_DATA_ID_MASK;

    /*
     * 这里保留原字段名 dev_no，但要注意：
     *   普通数据块：最低字节表示设备号；
     *   事件记录数据块：最低字节表示记录序号；
     *   总次数类 DI：最低字节可能是 00。
     */
    req->dev_no = (uint8)(req->data_id & 0xFFu);

    if(req->ctrl_code == C_READ_FOLLOW_DATA)
    {
        req->frame_seq = data_buf[4];
    }

    if((data_len > 4u) && (req->ctrl_code != C_READ_FOLLOW_DATA) )
    {
        req->payload_len = data_len - 8u;
        memcpy(req->payload, data_buf + 8, req->payload_len);
    }

    return PV_NORTH3_OK;
}

/*
 * 函数功能：
 *   根据原主站请求和业务层响应，组装 645 应答帧。
 *
 * 形参说明：
 *   req       原主站请求上下文，提供表地址、控制码、原始 DI、帧序号等信息。
 *   resp      业务层响应消息；读命令时 data/data_len 为应答数据。
 *   out_buf   输出完整 645 应答帧。
 *   out_size  输出缓冲区长度。
 *
 * 返回值：
 *   大于 0：生成的 645 应答帧长度；
 *   0：参数错误、msg_seq 不匹配或 DLT645_Data_Pack 组帧失败。
 *
 * 说明：
 *   读命令应答数据域为 DI + 业务数据。
 *   读后续命令应答数据域为 DI + 帧序号 + 业务数据。
 *   设置/写命令成功应答数据域长度为 0。
 *   本函数不手动 +0x33，交给 DLT645_Data_Pack 统一处理。
 */
uint16 Pv_North3_Frame_Build_645_Response(const PV_NORTH3_MASTER_REQ_MSG *req,
                                          const PV_NORTH3_BIZ_RESP_MSG *resp,
                                          uint8 *out_buf,
                                          uint16 out_size)
{
    uint8 ctrl_code;
    uint8 data_buf[PV_NORTH3_MAX_PAYLOAD_LEN + 5u];
    uint16 data_len;

    if((req == 0) || (resp == 0) || (out_buf == 0) || (resp->data_len > PV_NORTH3_MAX_PAYLOAD_LEN))
    {
        return 0u;
    }

    if(resp->msg_seq != req->msg_seq)
    {
        Inos_Print("Pv_North3_Frame: seq mismatch, req=%d, resp=%d", req->msg_seq, resp->msg_seq);
        return 0u;
    }

    ctrl_code = Pv_North3_Frame_Get_645_Response_Ctrl(req->ctrl_code, 0u);

    if((req->ctrl_code == C_SET_DATA) || (req->ctrl_code == C_SET_FOLLOW_DATA))
    {
        
        if(resp->result == 0u)
        {
            uint8 err = resp->err_code;
            return DLT645_Data_Pack((uint8 *)req->addr,
                                 0xD4u,
                                &err,
                                1u,
                                out_buf,
                                out_buf,
                                out_size);
        }
        else
        {
            return DLT645_Data_Pack((uint8 *)req->addr,
                                0x94u,
                                0,
                                0u,
                                out_buf,
                                out_buf,
                                out_size);
        }

    }
    else
    {
        //数据标识拷贝
        Pv_North3_Frame_Write_DI_To_645(data_buf, req->data_id);
        data_len = 4u;

        if(req->ctrl_code == C_READ_FOLLOW_DATA)
        {
            data_buf[data_len] = req->frame_seq;
            data_len++;
        }

        if(resp->data_len > 0u)
        {
            memcpy(data_buf + data_len, resp->data, resp->data_len);
            data_len += resp->data_len;
        }
    }
    //放回一帧数据长度
    return DLT645_Data_Pack((uint8 *)req->addr,
                            ctrl_code,
                            data_buf,
                            data_len,
                            out_buf,
                            out_buf,
                            out_size);
}

/*
 * 函数功能：
 *   698 协议帧层入口占位。
 *
 * 形参说明：
 *   frame      主站发来的完整 698 请求帧。
 *   frame_len  698 请求帧长度。
 *   out_buf    输出 698 应答帧缓冲区。
 *   out_size   输出缓冲区长度。
 *
 * 返回值：
 *   当前固定返回 0，表示 698 协议帧层尚未实现。
 *
 * 说明：
 *   后续可在这里补充 698 帧头校验、HCS/FCS 校验、APDU/OAD 解析和组帧。
 */
uint16 Pv_North3_Frame_Process_698(const uint8 *frame,
                                   uint16 frame_len,
                                   uint8 *out_buf,
                                   uint16 out_size)
{
    (void)frame;
    (void)frame_len;
    (void)out_buf;
    (void)out_size;

    return 0u;
}

//写命令中645解析帧错误应答
static uint8 Pv_North3_Result_To_645_Err(uint16 result)
{
    switch(result)
    {
        case PV_NORTH3_ERR_PASSWORD:
            return PV_NORTH3_645_ERR_PASSWORD;//密码错误

        case PV_NORTH3_ERR_NO_DATA:
        
            return PV_NORTH3_645_ERR_NO_DATA;//无后续数据

        default:
            return PV_NORTH3_645_ERR_OTHER;
    }
}
//645帧异常构建回复
uint16 Pv_North3_Frame_Build_645_Error_Response(const uint8 addr[6],
                                                uint8 req_ctrl,
                                                uint8 err,
                                                uint8 *out_buf,
                                                uint16 out_size)
{
    uint8 data_buf[1];
    uint8 err_ctrl;

    if((addr == 0) || (out_buf == 0))
    {
        return 0u;
    }
    switch(req_ctrl)
    {
        case C_SET_DATA:
            err_ctrl = C_SET_DATA_RES_D4;
            break;
        case C_SET_FOLLOW_DATA:
            err_ctrl = C_SET_FOLLOW_DATA_RES_D0;
            break;  
        case C_READ_DATA:
            err_ctrl = C_READ_DATA_RES_D1;
            break;
        case C_READ_FOLLOW_DATA:
            err_ctrl = 0xD2;
        default:
            err_ctrl = req_ctrl;
            break;

           
    }
    
    data_buf[0] = err;

    return DLT645_Data_Pack((uint8 *)addr,
                            err_ctrl,
                            data_buf,
                            1u,
                            out_buf,
                            out_buf,
                            out_size);
}
