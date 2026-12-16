# 掌上游乐场

面向 **微雪 ESP32-S3-Touch-AMOLED-2.16** 的触屏小游戏固件。采用 PlatformIO 和 Arduino 框架，固定为 480×480 显示方向。游戏可离线运行，在线升级和自动校时需要联网。

![游戏菜单](docs/previews/menu-1.png) ![第二页菜单](docs/previews/menu-2.png) ![第三页菜单](docs/previews/menu-3.png) ![第四页菜单](docs/previews/menu-4.png)

以上图片由固件使用的同一套绘图代码在电脑上生成，供查看界面效果。

## 游戏

| 游戏 | 操作 |
| --- | --- |
| 2048 | 四方向滑动合并，达到 2048 后可继续游玩 |
| 贪吃蛇 | 滑动改变方向，吃食物并避开墙壁和蛇身 |
| 俄罗斯方块 | 点击方向、旋转、下移和落下按钮；也支持滑动 |
| 推箱子 | 选择四个关卡之一，滑动或点击方向按钮，可撤销 |
| 记忆翻牌 | 点击翻牌，找出八组图案 |
| 扫雷 | 点击翻开，长按标记，也可切换标记模式 |
| 井字棋 | 点击空格，与电脑对战 |
| 打砖块 | 左右拖动挡板，轻触发球 |
| 重力迷宫 | 倾斜开发板控制小球，支持校准、方向按钮和三个关卡 |
| 反应力挑战 | 等画面变绿后立即点击，完成五轮并查看平均用时 |
| 黑白棋 | 点击亮点落子，执黑与电脑对战，自动处理跳过回合 |
| 二十四点 | 依次选择数字、运算符和第二个数字，可撤销、换题和查看原题解 |
| 节奏点击 | 在圆环收缩时点击对应区域，完成二十拍；提供视觉节拍 |

进入游戏会显示玩法说明。游戏顶部可暂停返回菜单或重新开始。2048 和贪吃蛇的最高分保存在设备的 NVS 中。

## v4 待机和菜单排序

按板载 Key3（GPIO18）熄屏并进入轻睡眠，再按一次唤醒。游戏会停在暂停界面。升级检查、下载和待重启期间不能进入待机。唤醒后保持离线。若轻睡眠接口不可用，固件会关闭屏幕并等待按键唤醒。

翻到主菜单最后一页，点击“编辑排序”。使用上下箭头调整游戏位置，可跨页移动。点击“保存顺序”写入设备，取消会放弃修改，重置可恢复默认顺序。编辑入口固定在末尾。

v3 在正常运行时保持 Wi-Fi 连接并尝试自动重连。v4 只在进入“联网与升级”菜单时开启 Wi-Fi，退出菜单或进入待机时关闭。进入菜单后自动连接已保存的网络，可等待自动校时并检查更新。日常游戏与时钟保持离线。

## 烧录现成固件

推荐首次安装 [v4 合并固件](firmware/pocket-arcade-v4-merged.bin)，包含十三款游戏、菜单时钟、在线升级、待机和排序。已有 v3、v2、v1 镜像仍保留。已安装 v3 时可通过菜单检查更新。合并镜像从地址 `0x0` 写入，包含引导程序、分区表和应用程序。烧录会覆盖原固件及镜像范围内的 NVS 数据，请先备份需要的数据。

在电脑安装 Python 和 esptool 5，连接支持数据传输的 USB 线，找到设备的串口后运行以下命令。将 `COM5` 换成实际端口。

```powershell
python -m pip install "esptool>=5,<6"
python -m esptool --chip esp32s3 --port COM5 write-flash 0x0 firmware/pocket-arcade-v4-merged.bin
```

若无法连接，可按住 BOOT、短按复位，再松开 BOOT 后重试。烧录完成后复位设备。在线升级使用 [v4 app.bin](firmware/pocket-arcade-v4-app.bin)。

## 联网、时钟和 OTA

1. 首次通过 USB 安装 v3 或更新版。旧版固件没有在线升级入口。
2. 在四格主菜单点击右上角时间，进入“联网与升级”，点击“联网设置”。
3. 手机连接屏幕显示的 `PocketArcade-xxxx` 热点，输入屏幕上的热点密码。若手机提示无互联网，保持连接。
4. 用手机浏览器打开 `http://192.168.4.1`，输入 2.4 GHz Wi-Fi 名称和密码。升级清单地址已预设为本仓库的 [manifest.txt](ota/manifest.txt)。保存后热点自动关闭，开发板连接路由器。
5. 联网后自动通过 NTP 校时，菜单显示北京时间（UTC+8）。板载 RTC 会保存同步时间，断电后的保持能力取决于 RTC 供电。首次校时前显示 `--:--`。
6. 点击“检查更新”。有更高版本时，确认升级并等待下载、SHA-256 校验和写入完成，再点击“重启升级”。升级期间保持供电和网络连接。

固件使用双 OTA 应用分区。下载失败或校验失败时保留当前启动版本。新版本首次启动后在屏幕和触摸初始化成功时确认；实际回滚能力取决于引导程序的回滚配置。HTTPS 使用证书包验证，清单包含 SHA-256。清单和镜像由仓库维护者控制，目前没有独立的固件签名机制。请保护 GitHub 账户和仓库写入权限。热点仅在设置期间开启，最多十分钟。

## 发布后续版本

本仓库的 `main` 分支提供公开的原始文件地址。每次发布时修改 `include/ota_manifest.h` 中的 `FirmwareVersion` 为递增整数，例如从 4 改为 5，再运行：

```powershell
./scripts/build.ps1
git add include/ota_manifest.h firmware ota
git commit -m "Release v5"
git push origin main
```

有其他源码改动时一并提交。构建脚本会生成 `firmware/pocket-arcade-v5-app.bin`、合并镜像及 `ota/manifest.txt`，并写入应用镜像的大小和 SHA-256。升级使用 `app.bin`，请勿在清单中填写合并镜像。设备会跳过版本号相同或更低的清单。网络访问 GitHub 原始文件的可用性取决于所在网络。

v4 清单通过 jsDelivr 的 GitHub 镜像下载应用，固定到发布提交 `4047e77895be474b45977ebd88012ca8ded066fa`，并继续校验 SHA-256。清单仍由 GitHub 托管。构建默认使用 GitHub 原始文件地址，也可用 `-OtaImageUrl https://...` 指定镜像地址。

## 从源码构建

安装 PlatformIO Core，进入项目目录运行：

```powershell
./scripts/build.ps1
```

脚本根据 `FirmwareVersion` 编译并生成应用镜像、合并镜像、SHA-256 校验文件和 OTA 清单。Windows 上 ESP32 链接器可能无法处理中文构建路径，脚本会将构建目录放到系统临时目录。也可通过 `-BuildDir C:\Temp\arcade-build` 指定纯 ASCII 路径。PlatformIO 环境名为 `waveshare_216`。

固件按 16MB Flash、8MB OPI PSRAM 配置。屏幕缓冲区使用 PSRAM。中文点阵字体已随源码提供，常规构建无需下载字体。修改界面文字后，可安装 Pillow 并运行 `python scripts/build_font.py` 重新生成字体。字体来源和许可见 [FONT-LICENSE.txt](FONT-LICENSE.txt)。

## 测试

`tests/test_games.cpp` 覆盖十三款游戏的核心规则，需要支持 C++17 的电脑编译器。例如：

```sh
g++ -std=c++17 -O1 -Iinclude src/games.cpp src/extra_games.cpp tests/test_games.cpp -o test_games
./test_games
python tests/check_levels.py
python tests/check_puzzles.py
```

测试包含推箱子地图可解性、迷宫连通性、24 点精确题解、节奏判定和菜单排序。`tests/render_preview.cpp` 可用电脑编译器运行并生成界面预览。重力迷宫使用 QMI8658 加速度计，进入时自动记录当前位置，游戏内可再次校准。传感器不可用时可用方向按钮。v4 的待机、唤醒和联网仍需实板验证。

硬件引脚与屏幕初始化参考 [微雪官方资料](https://docs.waveshare.net/ESP32-S3-Touch-AMOLED-2.16/)。
