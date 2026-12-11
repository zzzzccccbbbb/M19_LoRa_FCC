# M19 LoRa FCC 上位机

Windows 串口工具，用于测试 `m19_lora_fcc` 固件（ESP32-S3 + LR2021）。Qt 5.4.0 + MinGW 4.9.1 构建，运行目录 `Bin`。

只做 LoRa FCC：原先模板里的 IMU、摄像头、音频、LED、STM32G431 烧录、Pitch/Yaw 产测、Wi-Fi、蓝牙等 ADB 页面已全部移除，不再依赖 ADB 和 RV1126 主板。

## 快速开始

1. 用 USB 线连接 **ESP32-S3 的 USB 口**（USB Serial/JTAG，不是 UART 口），上电后固件停在 `esp32>` 等待命令。
2. 双击 `Bin/M19-LoRaFcc.exe`。
3. 进「串口连接」页 → 点「刷新」→ 下拉里选带 `USB Serial/JTAG` 或 `Espressif` 描述的 COM 口 → 点「打开」。
4. 连接后默认自动发一次 `status`，顶部状态条变绿显示 `● 就绪 esp32>` 即可开始测试。

端口下拉会显示 `COM 号 · 设备描述 (厂商)`，ESP32-S3 的 USB Serial/JTAG 会排在最前面，插拔后点「刷新」重新枚举。

## 页面结构

| 页 | 用途 | 下发指令 |
| --- | --- | --- |
| 串口连接 | 选口、波特率、打开/关闭、help、status | — |
| 射频参数 | Sub-G / 2.4G 频点功率、BW、SF | `set_subg_freq` `set_subg_power` `set_2g4_freq` `set_2g4_power` `set_bw` `set_sf` |
| 连续发射 | CW / MOD × 双频段，用于测功率和看频谱 | `start_subg_cw` `start_subg_mod` `start_2g4_cw` `start_2g4_mod` |
| 占空比 | Ton / Toff（us），实时显示占空比百分比 | `start_*_duty ton toff` |
| 单包 | 发一包 ASCII，留空则发 `FCC` | `tx_subg_pkt` `tx_2g4_pkt` |
| 接收 | 连续收，表格显示序号 / RSSI / SNR / len / payload | `start_subg_rx` `start_2g4_rx` |
| 日志 | 原始收发记录，可清空、保存 | — |
| 使用说明 | 内置帮助：连接步骤、页面分工、完整指令表、默认参数、操作要点、常见问题 | — |

界面是浅色主题（白卡片 + 黄绿强调色），字号统一在 13–17px，标签页用绿色下划线表示当前页。「使用说明」页把固件指令集和操作步骤都写在程序里，断网也能查；切换中英文时该页内容同步切换。

顶部状态条常驻，显示链路状态（未连接 / 等提示符 / 就绪）和当前射频状态，右侧「停止发射 / 接收」按钮会根据当前模式自动补 `stop_tx` 或 `stop_rx`。

## 典型操作

**测功率 / 看频谱**

1. 「射频参数」设好频点和功率 → 点「应用 Sub-G」。
2. 「连续发射」点 `Sub-G CW`，固件回 `-> ESP_OK`。
3. 测完点「停止发射」（或顶部停止），确认回 `stop_tx -> ESP_OK`。

**测占空比**

1. 「占空比」页填 Ton / Toff，页面右侧实时显示 `D = 37.5 %`。
2. 点任一 `Sub-G / 2.4G × CW / MOD` 按钮。
3. 固件回 `duty TX OK: ... Ton=480 us, Toff=800 us, D=37.5%`，核对数值。

**单包互通**

1. 两台设备分别打开上位机，一台 `start_subg_rx`，另一台在「单包」页填载荷后点 `Sub-G 发包`。
2. 接收端日志出现 `RX #1 RSSI=-85 SNR=8.5 len=3 payload="FCC"`，同时进「接收」表格。

**和厂测设备互通**

固件上电默认 BW 125 kHz / SF 7，厂测若用 SF12，先在「射频参数」把 BW/SF 改成一致再点「应用 BW/SF」，否则收不到。

## 参数范围（控件已限制，非法值点不下去）

| 参数 | 范围 |
| --- | --- |
| Sub-G 频率 | 863.0 – 928.0 MHz |
| 2.4G 频率 | 2400.0 – 2483.5 MHz |
| Sub-G 功率 | −10 – 22 dBm |
| 2.4G 功率 | −18 – 12 dBm |
| BW | 7.8 / 10.4 / 15.6 / 20.8 / 31.25 / 41.7 / 62.5 / 125 / 250 / 500 kHz |
| SF | 5 – 12 |
| Ton / Toff | 各 ≥100 us，且 Ton+Toff ≤ 1000000 us |
| 载荷 | 可打印 ASCII，≤200 字符 |

包模式（CR 4/5、前导 8、Sync 0x12、CRC on）固件写死，上位机不提供修改。

## 互斥规则

同一时刻只允许一种射频活动（CW / MOD / duty / 单包 / 接收）。切模式时上位机会先补一条 `stop_tx` 或 `stop_rx`；关闭串口或退出程序时如果还在发射/接收，也会补发停止指令，不会把 CW 留在空中。

## 通信约定

- 发送以 `\n` 结尾，固件忽略 `\r`。
- 固件有字符回显，上位机会过滤掉回显行。
- 以 `esp32>` 作为一条命令结束的标志，命令串行下发，不会互相踩踏；1.5 秒收不到提示符则按超时继续下发（只提示一次）。
- 成功看 `-> ESP_OK` / `set to` / `duty TX OK`，失败看 `failed:` / `ESP_ERR_*`。
- `status` 的多行输出会解析成「Sub-G 915.230 MHz / 22 dBm · 2.4G … · BW 125 kHz · SF 7」显示在「射频参数」页底部。

## 日志与配置

- 每次打开串口，在 `Data/lora_<COM>_<时间>.log` 实时写原始收发记录；「日志」页可另存。
- 界面配置存 `Data/LoRaFcc.ini`（端口、波特率、载荷、自动 status）；语言选择存 `Data/M19-LoRaFcc.ini`。
- 从旧版本升级时，会自动把 `Data/RV1126-Test.ini` 的语言设置迁移过来。

## 构建

用 Qt Creator 打开 `M19LoRaFcc.pro`，选 Qt 5.4.0 MinGW 32 位套件，Release 输出 `Bin/M19-LoRaFcc.exe`。需要 `QT += serialport` 模块，运行前确认 `Bin\Qt5SerialPort.dll` 存在（编译机上是 `E:\SoftWord\QT\5.4\mingw491_32\bin\Qt5SerialPort.dll`）。

### 构建路径要求（必须看）

Qt 5.4 的 `qmake.exe` 处理不了**绝对路径里的中文**。工程放在 `D:\Workdata\M19项目\03_测试与生产\Lora上位机` 时，Qt Creator 传绝对路径会报：

```
Cannot find file: D:\Workdata\M19项目\03_测试与生产\Lora上位机\M19LoRaFcc.pro.
```

同一个工程在命令行用相对路径 `qmake M19LoRaFcc.pro` 却能成功，所以这不是文件缺失。不用搬工程，给它在英文位置开一个目录联接即可（文件实际位置不变）：

```bat
mklink /J D:\Workdata\M19_LoRa_FCC "D:\Workdata\M19项目\03_测试与生产\Lora上位机"
```

之后在 Qt Creator 里从 `D:\Workdata\M19_LoRa_FCC\M19LoRaFcc.pro` 打开工程。已验证该入口下 `qmake` + `mingw32-make` 能完整编译并启动。

Qt 5.4 不认识 Windows 10 版本号，控制台那行 `Qt: Untested Windows version 10.0 detected!` 是警告，可以忽略。

### 界面自检参数

程序支持两个只在排查界面时用的参数，正常使用不需要：

```bat
M19-LoRaFcc.exe --tab 7 --screenshot out.png
```

`--tab N` 指定打开后切到第 N 个页（0 = 串口连接 … 7 = 使用说明），`--screenshot <路径>` 渲染一次窗口存成 PNG 后自动退出，方便在没有截图工具的环境里核对排版。

## 和固件配合的注意事项

上位机只是把指令文本写进串口，**不改固件，也不需要固件为上位机做任何改动**。协议层面保持以下约定即可长期兼容：

- 命令名与参数顺序（`start_subg_cw_duty <ton> <toff>` 等）不变。
- 每条命令执行完打印结果后输出 `esp32>` 提示符。上位机靠它判断命令完成；若改成别的提示符，需要同步改 `src/loraform.cpp` 里的 `esp32>` 判断。
- 收包行格式保持 `RX #<n> RSSI=<int> SNR=<float> len=<n> payload="..."`，上位机用正则解析进表格。
- `set_*` 只影响当前运行，掉电回默认值。若希望掉电保存，需要在固件侧写 NVS，这是固件的事。
- 固件上电不自动发射，空闲等命令；上位机也不在打开串口时主动发任何射频指令。

另外两点实操提醒：

- 用 **USB Serial/JTAG 口**时，打开串口拉 DTR/RTS 不会导致复位。若改用 UART 口（CH343 / CP210x），Qt 打开串口可能触发 ESP32 自动复位，需要固件或硬件侧处理。
- 同一个 COM 口只能被一个程序占用，同时开两个上位机会有第二个打不开。
