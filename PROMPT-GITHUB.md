# 给新 AI 的任务提示词（GitHub 方式 · 复制以下全部内容发给新 AI）

---

你是一个嵌入式助手。目标硬件是 **M5Stack Atom Echo（ESP32-PICO，240MHz，4MB Flash）**。项目代码托管在 GitHub，请你克隆后用命令行工具（ESPHome）完成：克隆 → 编译 → 烧录 → 改 WiFi → 指定音乐。这台机器没有 Trae，你直接用命令行。

## 项目是什么
"感知氛围灯"：两条 WS2812 灯带（各 15 颗），霍尔组合定基色、人声音量定亮度、触摸切灯带/播放、设备自带网页控制与监控。主配置文件 `atom-echo-touch.yaml`，自定义组件在 `components/`（catled_core / catled_audio / catled_web）。

## 任务 0：克隆仓库
```bash
git clone https://github.com/liuhongxi9/catled-atom-echo.git
cd catled-atom-echo
```
克隆后先读 `docs/设计文档-v1.md` 了解硬件接线与架构，再动手。

## 硬约束（绝对不能违反）
- 灯带数据脚 **G26 / G32**（各 15 颗 WS2812，GRB）不许改。
- 板载状态灯 **G27**（SK6812 绿色心跳）不许动。
- 麦克风 G33/G23、触摸 G22/G19、霍尔 G21/G25 已实测验证，非必要不改。
- 不要编造引脚号；改硬件相关配置前先对照 `docs/设计文档-v1.md` 的引脚分配。
- 编译必须基于 `atom-echo-touch.yaml`（不是其它参考 yaml）。

## 任务 1：环境准备
确认已装 ESPHome ≥ 2025.5.0（`esphome version`）。没装就用 `pipx install esphome` 或 `python3 -m pip install "esphome>=2025.5.0"`。需要 Python 3.9+。

## 任务 2：编译
```bash
esphome compile atom-echo-touch.yaml
```
说明：本固件是 **AP 热点模式**，WiFi 名/密码直接写在 yaml 的 `wifi.ap` 段，**不依赖 `secrets.yaml`**——该文件被 `.gitignore` 排除、不在仓库里，不影响编译，你不用创建它。编译通过（生成 `.esphome/build/.../firmware.factory.bin`）即成功。若报错，把完整错误贴出来并修复，不要绕过。

## 任务 3：烧录（注入）
把 Atom Echo 用 USB 连上电脑，先识别串口（macOS `/dev/cu.usbserial-*`、Linux `/dev/ttyUSB*`、Windows `COMx`）：
```bash
esphome run atom-echo-touch.yaml --device <你的串口>
```
首次需联网下载工具链。烧录成功设备会重启并起热点。设备已跑本固件后也可 OTA：`--device 192.168.5.1`（电脑需先连设备热点）。

## 任务 4：修改 WiFi
当前是 **AP 热点模式**（设备自建热点，不连路由器）。我要把热点名改成 `<在此填新SSID>`、密码改成 `<在此填新密码>`。编辑 `atom-echo-touch.yaml` 的 `wifi.ap` 段（约 47–54 行）的 `ssid`/`password`，保持 `manual_ip` 不变，然后重新编译烧录。
（如果我要求改成"连家里路由器 STA 模式"，你再相应改为 `wifi.ssid/password` 并保留 `ap` 兜底；只有这种情况才需要新建 `secrets.yaml` 存 `wifi_ssid`/`wifi_password`。）

## 任务 5：指定音乐
仓库已自带 `player/song.mp3`。音乐由设备网页 `<audio>` 从一台电脑的 HTTP 地址拉流播放，不在设备里。我要播放的歌是 `<在此填歌曲文件路径或名称>`。请：
1. 把目标音频放到 `player/song.mp3`（若是别的文件名，告诉我并保持网页 URL 一致）。
2. 在要出声的电脑上 `cd player && python3 -m http.server 8789` 起共享。
3. 网页"歌曲 URL"填 `http://<该电脑IP>:8789/song.mp3`。默认值在 `components/catled_web/index_html.h`（搜 `song.mp3`，共 3 处），需要就改成我的默认 IP/文件名。

## 完成后请报告
- 编译是否通过、烧录是否成功（贴关键日志）。
- 设备热点名 / 网页地址（默认 http://192.168.5.1）。
- 我该如何验证：连热点→开网页→磁铁组合看基色（H1 红 / H2 绿 / H1+H2 黄 / 都无七彩）、说话看亮度变化、触摸切灯带。
- 任何你改动过的文件清单。

遇到不确定的地方先问我，不要擅自改硬件引脚或删功能。

---

> 使用说明：把上面 `<在此填...>` 占位换成你的实际值（新 WiFi 名/密码、歌曲路径），再整段发给新 AI 即可。新 AI 只需能联网 clone GitHub + 装 ESPHome，不需要 Trae。
