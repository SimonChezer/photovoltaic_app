# Pv_North3 分层示例

这个目录是根据 `User/Pv_North3.h`、`User/Pv_North3.c` 重新拆出来的一套分层示例代码。

注意：

- 不修改 `User` 文件夹里的任何文件。
- 这里的函数都使用新的分层前缀，避免和 `User/Pv_North3.c` 里的函数重名。
- 当前代码主要用于你对照理解分层结构，真正接入工程时需要把这些文件加入对应工程配置。

四层说明：

1. 协议帧层：`Pv_North3_Frame.h/.c`
   - 负责 645 帧解析、DI 字节序转换、密码校验、645 应答组帧。
   - 698 入口先保留占位。

2. DI 查表层：`Pv_North3_DiTable.h/.c`
   - 负责 DI 表、控制码匹配、设备号/事件记录序号合法性判断。
   - 输出命中的 `PV_NORTH3_DI_ITEM`，其中包含业务命令 `biz_cmd`。

3. 北向业务适配层：`Pv_North3_Biz.h/.c`
   - 负责把北向请求转换成业务消息。
   - 读命令等待业务层数据。
   - 写/设置/调控命令投递成功后立即组成功应答，不等待业务层执行结果。

4. 消息通道层：`Pv_North3_Channel.h/.c`
   - 封装 `Inos_App_Message_Send/Rec`。
   - 封装 `Inos_Task_Message_Send/Rec`。
   - 处理 APP 消息前 4 字节系统消息头。
