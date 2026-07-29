# 陆空协同无人机系统地面站

这是基于 `LandScreen-master` 的 Qt Widgets/C++ 地面站初版工程。它保留了模板项目的核心思路：全屏触摸 UI、地图绘制、右侧状态面板、底部日志、TCP 自动重连和按行解析通信数据；但业务语义已改为 2026 年 D 题“陆空协同无人机系统”。

## 工程结构

```text
GroundStationQt/
  CMakeLists.txt
  src/
    main.cpp
    GroundStationWindow.*   # 主窗口、任务按钮、链路状态、日志
    FieldMapWidget.*        # 400cm x 500cm 场地、H点、小车轨迹、UAV/UGV标记绘制
    TelemetryTypes.*        # 数据结构、S->XY映射、JSON/串口帧解析
    UgvTelemetryLink.*      # 小车无线数传/USB-TTL串口接口，支持仿真降级
    UavTcpClient.*          # 无人机机载电脑 TCP JSON 接口，支持自动重连
```

## 构建方式

需要 Qt 6，推荐组件：

- `Qt6::Core`
- `Qt6::Widgets`
- `Qt6::Network`
- `Qt6::SerialPort`，可选；缺失时工程仍可构建，但小车串口只保留仿真接口

在装好 Qt 和 CMake 的机器上：

```bash
cmake -S GroundStationQt -B GroundStationQt/build
cmake --build GroundStationQt/build
```

树莓派触摸屏运行时会默认 `showFullScreen()`。

## 当前已实现

- 400cm x 500cm 场地俯视图绘制。
- H 起降点、A/B/C/D 小车轨迹关键点、闭合黑线轨迹绘制。
- 小车 `S` 里程到场地 `(X,Y)` 的硬编码映射接口。
- UAV/UGV 实时位置显示接口。
- 规划航路占位线接口：`FieldSnapshot::plannedWaypointsCm`。
- UGV/UAV 轨迹占位接口：`FieldSnapshot::ugvTrailCm`、`FieldSnapshot::uavTrailCm`、`UavState`。
- UGV 串口帧解析接口：`UgvTelemetryLink`。
- UAV TCP JSON 接口：`UavTcpClient`。
- 任务阶段按钮：起飞、搜索、伴飞、抛投、降落、返航、急停。
- 任务模式选择：任务A“抛投”，任务B“动态降落”。
- 仿真模式：无硬件时自动推送 UGV/UAV 假数据，方便检查 UI。

## 小车 -> 地面站：串口帧格式

小车端建议优先使用简单文本帧，方便 STM32 发送。每帧以 `\n` 结束。

最简里程帧：

```text
POS:150.0\n
```

推荐键值帧：

```text
UGV,ODOM,seq=12,t_ms=15320,s_cm=184.5,v_cmps=26.1,state=tracking\n
```

可选 JSON 帧：

```json
{"type":"ugv_odom","seq":12,"t_ms":15320,"s_cm":184.5,"v_cmps":26.1,"mode":"tracking"}
```

字段约定：

| 字段 | 含义 | 单位 |
| --- | --- | --- |
| `s_cm` / `s` | 小车从 A 点出发沿黑线顺时针累计里程 | cm |
| `v_cmps` / `v` | 小车沿轨迹线速度 | cm/s |
| `state` / `mode` | 小车状态，如 `start`、`tracking`、`stop` | - |
| `x_cm`,`y_cm`,`yaw_deg` | 可选。如果 STM32/上位机已算出二维坐标，可直接覆盖地面站映射结果 | cm / deg |

地面站内置的 `S -> (X,Y)` 轨迹模型：

- 原点：场地左下角。
- H 点：`(75, 75)`。
- A 点：`(150, 200)`。
- B 点：`(150, 350)`。
- C 点：`(300, 350)`。
- D 点：`(300, 200)`。
- 上下半圆半径：`75cm`。
- AB、CD 直线段：`150cm`。

## 地面站 <-> 无人机：TCP JSON 格式

地面站作为 TCP Client，连接无人机机载电脑网关。每个 JSON 对象一行，以 `\n` 结束。无人机端可以用 Python/ROS 2 节点开 TCP Server，把 JSON 转换为 ROS 2 话题/服务。

地面站下发命令：

```json
{"type":"gcs_cmd","seq":1,"cmd":"takeoff","payload":{"mission":"任务A: 抛投","target_alt_cm":150}}
```

常用 `cmd`：

| cmd | 含义 |
| --- | --- |
| `takeoff` | 起飞到 150cm 左右并悬停 |
| `search` | 前往预设搜索/拦截航点 |
| `track` | 切入小车平台视觉伺服 |
| `drop` | 触发抛投机构 |
| `land` | 动态降落到小车平台 |
| `return_home` | 返回 H 点 |
| `emergency_stop` | 紧急停机/悬停/保护动作，具体由无人机端实现 |

无人机上报状态：

```json
{
  "type": "uav_state",
  "t_ms": 32100,
  "phase": "track",
  "x_cm": 180.2,
  "y_cm": 260.1,
  "z_cm": 151.0,
  "yaw_deg": 87.0,
  "target_locked": true,
  "err_x_px": 8.0,
  "err_y_px": -5.0,
  "battery_v": 15.2
}
```

## 后续需要接入的位置

- `UgvTelemetryLink::readPort()`：接真实 USB-TTL 数传。
- `TelemetryTypes::parseUgvFrame()`：如果 STM32 最终协议改变，只改这里。
- `UavTcpClient::processLine()`：如果无人机状态上报字段改变，只改这里。
- `GroundStationWindow::sendMissionCommand()`：如果 ROS 2 网关需要更多参数，在 payload 里扩展。
- `FieldSnapshot::plannedWaypointsCm`：接入实际拦截航点、返航航点或视觉搜索路径。
- `FieldSnapshot::ugvTrailCm` / `FieldSnapshot::uavTrailCm`：后续可接入两条独立轨迹回放。
