# 光伏 APP 目录结构说明

```
photovoltaic_App/
├── App_Info/                      # APP信息
│   ├── Inos_App_Info_Cfg.h        # APP配置选择
│   └── Inos_Normal_App_Info_Cfg.h # APP信息、权限配置
│
├── Comps/                         # APP组件
│   ├── Inverter/                  # 北向通道任务
│   │   ├── ginlong/               # 古瑞瓦特 (Ginlong/Solis) 逆变器适配
│   │   ├── huawei/                # 华为逆变器适配
│   │   └── sungrow/               # 阳光电源 (Sungrow) 逆变器适配
│   └── Proto_Comps/      	       # 光伏功能任务
│   |   ├── DLT645/                # DL/T 645 多功能电能表通信协议
│   |   ├── DLT698/                # DL/T 698 电能信息采集与管理系统通信协议（预留）
│   └── └── Modbus/                # Modbus 通信协议
│
├── doc/                           # 文档目录（预留）
│
├── framework/                     # 基础框架层（预留）
│
├── EWARM/                         # IAR工程
|
├── EWARM/                         # IAR工程（PQ版）
| 
├── Pub/                           # 通用函数（CRC，格式转换）
|
├── Test/                          # 测试目录（预留）
|
├── User/                          # 应用层主程序
│   ├── main.c                     # 主入口文件
│   └── CommonUnits/               # 公共功能单元（公共消息队列等）
│   └── NorthCommu/                # 北向通道任务
│   └── Photovoltaic/      	       # 光伏功能任务
└── └── SouthManage/               # 南向设备管理任务
```
