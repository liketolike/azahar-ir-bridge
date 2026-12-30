# azahar-ir-bridge

给 [Azahar](https://github.com/azahar-emu/azahar)（3DS 模拟器）打的**红外桥接补丁**：
在两个 Azahar 实例之间用本地 TCP 转发红外通信（`ir:u` 与 `ir:USER`），
模拟两台 3DS 顶部红外口对齐互通。

目标场景：复刻 Gen6 Local Distributor 派送——实例 A 跑派送软件当 Host，
实例 B 跑宝可梦 X/Y 用神秘礼物接收。活动数据决定走本地无线（Multiplayer 房间）
还是红外（本桥接），两个通道都要开。

当前版本：**v7**（2026-12-30）。修订记录见 [CHANGELOG.md](CHANGELOG.md)。

## 用法

1. 两个实例各一份独立 `user` 文件夹，用户名不同，先备份存档。
2. A：Emulation → Configure → Network 最下面 **Infrared Bridge** 选
   **Host (distributor / player 1)**，保存。
3. B：同一位置选 **Client (game / player 2)**，地址 `127.0.0.1`、端口 `24873`，保存。
4. **两边各重启一次模拟器**，设置才生效（桥接在游戏启动时读配置）。
5. 两边进同一个 Multiplayer 房间（A 建 Unlisted 房，B 用 `127.0.0.1` 直连）。
6. A 启动派送软件按住 X+Y 进入派送（出现暂停提示按 A 开始）；
   B 进 XY 神秘礼物，按活动类型选「通过本地无线接收」或「通过红外接收」。

环境变量仍可覆盖设置（脚本启动用）：`AZAHAR_IR_BRIDGE=host|client|off`、
`AZAHAR_IR_BRIDGE_ADDR`、`AZAHAR_IR_BRIDGE_PORT`。设置与环境变量二选一，不要混用。

## 构建

仓库里的 `azahar-ir-bridge.patch` 基于 Azahar master `47578f8`。
GitHub Actions 工作流会克隆该提交、打补丁、用官方 MXE 环境构建 Windows 版，
产物为 artifact `azahar-windows-mxe-ir-bridge`。

## 验证状态（实话）

- 已验证：Windows 编译、设置界面、协议单元测试、桥接层配信模拟
  （30 场景 27 通过，含真实尺寸 Wonder Card 264B/784B、断开重连、故障注入）。
- **未验证**：游戏内派送 ↔ 神秘礼物接收全链路还没在实机上跑过。
  派送软件/XY 实际走 `ir:u` 还是 `ir:USER`、是否校验 role/network_id，
  要靠第一次实测的双实例日志（`user/log/azahar_log.txt`）确认。

日志里记录了桥接连接状态、游戏调用的服务、device_id、role/network_id、
每包字节数和丢包计数，卡住时发两边日志即可定位。
