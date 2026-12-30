# 修订记录

每版的问题大多由配信模拟的探针场景先暴露（模拟派送机 Host 与模拟 XY Client
走真实桥接协议代码），修完把探针转成普通回归场景。探针编号 P01–P08。

## v7 — 2026-12-30（cf27fbd，Actions 构建 #8 成功）

修大 payload 分片，三个探针转回归：

- **P07 小接收缓冲卡死**：游戏 Initialize 的接收缓冲小于一个最大 IRNOP 包
  （0x3FFF）时，包永远进不了客体缓冲、整笔卡在等待队列。
  现按客体缓冲数据容量切小包（容量-5，上限 0x3FFF）；
  附带修超大 pending 队头包永远装不下堵死队列的问题（报错丢弃）。
  真实尺寸 Wonder Card（264B/784B）行为不变。
- **P01 >1MiB 单次发送断链假成功**：接收端把超限帧当协议错误断链、
  数据全丢，发送端却报告成功。现发送端把 ir:u/ir:USER 大 payload
  切成 262128B 桥接帧（16×0x3FFF 整包对齐），对端不再断链。
- **P02 ir:u >256KiB 单帧整帧丢弃**：接收激活时也静默丢。
  现接收端分片入队、片间排空，256KiB 上限只约束无人消费时的缓冲。

模拟：新增 S19–S22（原始单帧 300KiB、极小 1KiB 缓冲、>1MiB 发送、
超大队头丢弃），共 30 场景 27 通过 / 0 失败 / 3 探针待修；
ASan/UBSan 干净；协议测试新增大发送分片用例。

## v6 — 2026-12-29（91ca6c4，Actions 构建 #7 成功）

修连接状态机的 machine_id/network_id，两个探针转回归：

- **P03**：`SetOwnMachineId` 后 network_id 不更新，收到的包地址还是旧 id，
  游戏按新 id 过滤会丢包。现显式 id 立刻同步 network_id。
- **P06**：双 Client/双 Host 误配协商翻转角色后，两边 network_id 相同。
  现区分游戏显式 id（`machine_id_explicit`，永不覆盖）与角色默认 id
  （按有效角色重派，Host=1/Client=2）；Finalize/读档清 id，不串到下一会话。

模拟：新增 S15–S18，共 26 场景 20 通过 / 6 探针待修。

## v5 — 2026-12-28（5024457，Actions 构建 #6 成功）

修断开/重连竞态：旧连接的读写回调没有连接身份，对端在大包写入途中关闭又
立刻重连时，旧回调可能关掉新连接、弹错写队列、并发读写损坏数据，
或把旧会话数据送进新连接。现每条连接带 generation token，回调与发送都校验，
过期回调自丢弃；写队列共享所有权防悬空缓冲；accept/connect 防重入；
Client 地址非法时回退 127.0.0.1 并记日志（此前会静默永远连不上）。
说明文档同步更正：接收通道由活动类型决定，本地无线房间与红外桥接都要开。

## v4 — 2026-12-25（fc697ff，Actions 构建 #5 成功）

红外桥接开关进模拟器设置：Emulation → Configure → Network 底部
Infrared Bridge 组（Disabled/Host/Client、地址默认 127.0.0.1、端口默认 24873），
持久化为 `ir_bridge_mode/address/port`，桥接首次创建时读取，改后需重启模拟器；
`AZAHAR_IR_BRIDGE*` 环境变量仍覆盖设置，旧 start-host/start-client bat 继续可用。

## v3.1 — 2026-12-25（仅打包修复，程序同 v3）

修一键双开 bat 不生成 start-host/start-client、说明却让双击它们的矛盾；
说明改写为派送软件 ↔ XY 神秘礼物场景。

## v3 — 2026-12-24（a1d6320，Actions 构建 #3 成功）

审计派送链路后的一批修复：接收缓冲满不再丢包（1MB 有界 pending 队列，
Release 后排空，溢出计数记日志）；超大 IRNOP 分片而非丢弃（上限 0x3FFF）；
对端断开重连后允许再次发送（重复派送不被拒）；同角色自动协商
（Host 绑定失败退 Client，Client 多次失败试 Host）；ir:u 发送不再取消
进行中的接收；LED 状态转发；ReceiveIrnop 截断余量保留；
Initialize 参数校验防下溢/除零；SendIrNop 大小钳制不崩；
GetReceiveSizeFreeAndUsed 报字节数；错误结果记真实错误并同步共享内存头；
读档重写桥接头并通知连接状态；断开/Finalize/重连清陈旧队列
（ir:u 与 ir:USER）；桥接写队列 4MB 上限；日志含连接状态/角色/id/分片/丢包。
原 v3 包的双开 bat 有缺陷，不要用，用 v3.1 起的包。

## v2 — 2026-12-23

修 v1 在官方 MXE clang++ 下编译失败（serialize 访问未完整类型，
本地 g++ 只警告）；加接收队列上限、参数校验、mswsock 链接保险。

## v1 — 2026-12-23

首版补丁（基于 Azahar master 47578f8）：环境变量开关的本地 TCP 桥接，
转发 ir:u 与 ir:USER，协议单元测试通过；当时无 Windows 构建、无游戏内测试。

## 待修探针（语义待实机日志确认后再改）

- **P04**：对端 Require 后，本端未发 Require 就报已连接并能收到数据。
- **P05**：对端 Disconnect 后客体缓冲可能残留旧包，新旧卡可能混杂。
- **P08**：ir:u 部分接收（如 400/1000）跨断链重连静默续传。

## 未验证项

游戏内派送 ↔ 神秘礼物接收全链路未实测；派送/XY 走 ir:u 还是 ir:USER、
device_id、是否校验 role/network_id/machine_id、XY 的 Initialize 缓冲大小、
未文档化命令的真实语义、波特率/时序（现为 TCP 瞬时送达）均待实机日志确认。
