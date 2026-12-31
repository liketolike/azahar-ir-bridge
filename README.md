# azahar-ir-bridge

给 [Azahar](https://github.com/azahar-emu/azahar)（3DS 模拟器）打的**红外桥接补丁**：在两个 Azahar 实例之间用本地 TCP 转发红外通信（`ir:u` 与 `ir:USER`），模拟两台 3DS 顶部红外口对齐互通。

目标场景：复刻 Gen6 Local Distributor 派送过程——A 实例运行派送软件当 Host，B 实例运行宝可梦 XY，用神秘礼物接收。活动数据决定走本地无线还是红外，两个通道都要开：本地无线活动在神秘礼物里选「通过本地无线接收」，红外活动才选「通过红外接收」。

## 当前版本

**v9**（2026-12-31）。A/B 两边请使用同一版本。升级前备份存档，升级时可将旧的 `Azahar-A\user`、`Azahar-B\user` 整个拷过来。

v9 优化合并帧解析和桥接启动时序，补充独立协议测试与 CI，并固定补丁换行。详细记录见 [CHANGELOG.md](CHANGELOG.md)。

## 用法

1. 解压 Windows 包，双击 `一键双开准备.bat`，生成 `Azahar-A` 和 `Azahar-B`。不要直接用 `Azahar-IR` 文件夹开游戏。两边改成不同的用户名，先备份存档。A 装派送 CIA 和活动存档，B 放宝可梦 XY 和存档。
2. A 打开 `Azahar-A\azahar.exe`，Emulation → Configure → Network 最下面的 Infrared Bridge 选 **Host**，保存。B 打开 `Azahar-B\azahar.exe`，选 **Client**，地址 `127.0.0.1`、端口 `24873` 不改，保存。
3. **两边各重启一次模拟器**，设置才生效（桥接在首次创建时读配置）。
4. 两边进同一个 Multiplayer 房间：A 建房选 Unlisted，B 用 `127.0.0.1` 直连。红外桥接和本地无线房间两个都要开。
5. 确认日期在活动派送期内（Azahar 用电脑日期）。A 打开派送软件（黑屏正常），按住 **X+Y** 启动派送，出现暂停提示按 **A** 开始，保持 A 不要关、不要读档。
6. B 打开 XY，标题画面选神秘礼物，按活动类型选接收通道。搜到派送后确认接收，等传完不要关任何一边。成功后进游戏到宝可梦中心找派送员领取，领取后存档，去卡片册确认。
7. 不管成败，关掉两个 Azahar 后保留两边 `user\log\azahar_log.txt`，日志能定位卡在连接、握手还是传输。

环境变量 `AZAHAR_IR_BRIDGE*` 仍可覆盖设置，用于脚本化启动。

## 构建

补丁基于 Azahar master `47578f8`。Windows 版由 GitHub Actions 构建（见仓库 Actions 记录），构建产物中的 `azahar.exe` 已验证包含红外桥接设置开关与对应版本的修复字符串。

## 验证状态

- v9 增加了协议头文件的独立测试，覆盖分片、合并帧、长度边界、队列和连接代次。安装 Python 3.10+ 与支持 C++20 的编译器后，运行 `python tests/run_protocol_tests.py --compiler g++`。Clang 可用 `--compiler clang++`。GitHub Actions 的 **Test IR bridge protocol** 工作流也会运行这些测试。
- Windows 检出时通过 `.gitattributes` 保持补丁为 LF，便于 `git apply`。桥接启动使用一次性初始化，并在启动网络线程前注册首个回调。合并帧解析每次读取最多整理一次缓冲区。
- 原仓库记录的配信模拟结果为 31 个场景中 29 个通过、0 个普通失败、2 个探针待确认（P04/P05），并记录了 ASan/UBSan 检查通过。该模拟程序未随仓库提交，无法通过上述独立测试复现其结果。
- **游戏内派送到神秘礼物接收的全链路尚未实测**，不能保证完美。派送软件与 XY 实际走 `ir:u` 还是 `ir:USER`、Initialize 缓冲大小、是否调用 SetOwnMachineId，只能靠实机日志确认。

每版修了什么见 [CHANGELOG.md](CHANGELOG.md)。
