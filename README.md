# SurfXR

SurfXR 从 **1.0.0** 开始独立版本管理，基于开源 **ALVR** 修改，保留其来源、版权及许可证。产品版本与底层 v21 协议版本分离；不会查询或安装 ALVR 更新。迁移与验证范围见 [SurfXR 迁移](surfxr/docs/SURFXR_MIGRATION.md)。

[English](README.en.md) | 简体中文

**SurfXR** 将 Windows PC 的桌面和 SteamVR 画面串流到 **Steam Frame**。PC 上运行 SurfXR 控制面板，头显上运行配套的 **SurfXR**；你可以在头显里操作桌面，也可以切换到 PC VR 游戏。使用完整发布包即可安装，不需要先配置编译环境。

本仓库将双端源码、构建入口和协议扩展放在一起维护。你可以手工贡献，也可以把需求交给自己的编程 agent；维护方式不依赖特定 agent 产品或维护者的历史聊天。

<a id="user-features"></a>

## 有哪些实用功能

| 功能 | 能帮你做什么、在哪里开启 |
|---|---|
| 安全区同步 | 将 Steam Frame 的有效安全区同步到 PC SteamVR，并匹配站立空间，减少两端重复设置。头显 `Devices → SAFETY BOUNDARY` 默认开启。 |
| 手柄关闭后完全断开、隐藏 | 关闭头显 `Devices → VR CONTROLLERS` 后，向 PC SteamVR 报告双手已断开并释放按键，避免手柄停在最后的位置；本地菜单和桌面操作仍可使用。实体手柄关机或断连，也会按 Frame 上报的连接状态同步。 |
| 桌面与 PC VR 随时切换 | 用同一个客户端操作 Windows 桌面、进入 SteamVR；双击左手 `View` 或右手 `Menu` 即可切换，处理桌面事务后再回到 VR。 |
| 多屏桌面与虚拟键盘 | 将 PC 显示器摆成浮动面板，调整位置、大小和曲率；用手柄点击、右键、滚动及输入。键盘可固定在空间或附着到手柄，具体操作见[手柄与内置菜单](#controller-guide)。 |
| 注视区域串流 | 高分辨率区域跟随视线，小幅抖动会被过滤，连续移动时按采样延迟调整位置。外围画面采用多点采样来减少锯齿和闪烁。高清区宽高在连接时确定。PC“快捷设置 → 画面与性能 → SurfXR gaze streaming”和 Frame 连接界面 `Stream → Gaze streaming` 均需开启。Frame 端断开后修改，下次连接生效；PC 端改动按提示重启 SteamVR。不支持时使用全帧视频。 |
| PC 鼠标与 VR 光标优先级 | 在头显 `Devices → CURSOR PRIORITY` 选择 `VR HAND` 或 `PC MOUSE`，决定两边同时移动时谁优先，减少操作同一个桌面时的光标争抢。 |
| 可自定义的小 HUD | 在 `Diagnostics → OVERLAYS → MINI HUD` 开启 FPS、延迟估计等信息，调整内容、位置和大小，也可设为看向 HUD 时才显示。详见[客户端小 HUD](#mini-hud)。 |

安全区同步会更新 **PC SteamVR 当前的房间边界和站立原点**，保留坐姿校准及边界显示偏好。关闭同步只停止后续更新，**不会恢复 PC 原来的安全区**；需要恢复时，请在 PC SteamVR 重新设置。它同步的是已有边界，不会代替头显的安全区设置。

`VR CONTROLLERS` 是双手共用的转发开关。关闭后仍能用已连接的实体手柄操作 SurfXR 本地界面，重新打开即可恢复向 PC 转发；实体手柄的关机状态则以 Frame 检测结果为准。游戏自行绘制的手柄模型是否隐藏，由游戏处理。

<a id="user-guide"></a>

默认网络端口已与 ALVR 错开：串流使用 `19943–19952`，面板 API 使用 `18082`。升级需配套更新 PC 和 Frame；旧默认端口会自动迁移。详见[端口表与升级说明](surfxr/docs/NETWORK_PORTS.md)。

## 使用指南

### 第一次使用

准备一台 Windows 10/11 x64 电脑和 Steam Frame。先去 [Releases](https://github.com/1506594736/SurfXRStreamer/releases) 查看是否已有配套安装包。如果只有源码，请等待打包，或由维护者运行 [Build only](https://github.com/1506594736/SurfXRStreamer/actions/workflows/build.yml)，从成功构建的 `windows-packages` 下载。GitHub 的 **Code → Download ZIP** 只有源码。

运行 `SurfXR-Windows-setup.exe`，完成时保留勾选“运行 SurfXR”。便携版请完整解压后运行 `SurfXR Dashboard.exe`。两种完整包都包含头显客户端，使用时无需安装 WSL 或编译工具。以下步骤适用于主分支，旧版界面可能不同。

1. **配置电脑**。在“首次设置”或侧栏“安装”中点**一键配置电脑**，按 Windows 提示授权。SurfXR 会配置局域网防火墙规则，按需安装并启动桌面串流服务。只用桌面可以取消勾选 VR 选项。玩 VR 游戏请先安装 Steam，安装并打开一次 SteamVR，保留勾选再点“一键配置电脑”。未检测到 SteamVR 时仍可使用桌面。
2. **安装到头显**。电脑和头显接入同一局域网或使用 6 GHz 直连。在“安装到 Steam Frame”中选择[Valve 配对（实验性）](#valve-pairing)或手动 SSH。已安装配套版本并完成 SurfXR 配对的用户可跳过这一步。
3. **开始串流**。配对成功后保持电脑端运行。在头显打开 SurfXR，选择对应网络，点“查找电脑”，选中这台电脑，再点“桌面”或 SteamVR。也可点“输入地址”填写**电脑 IP**。当前模式会高亮，点另一个入口即可切换。需要结束串流时，点状态栏旁的“断开连接”。

**下次使用**只需保持电脑端和服务运行，直接从头显连接。电脑重启后若服务未运行，可在“安装 → 手动管理服务、驱动与防火墙”点“启动服务”。需要开机自动启动时，前往“快捷设置 → 启动与诊断”单独开启。

**升级电脑端**时，一键配置会保留已安装的服务。若要更新服务程序，先结束串流，在“安装 → 手动管理服务、驱动与防火墙”依次停止服务、安装或更新服务、启动服务。手动管理中也可单独检查驱动、移除防火墙规则。

<a id="valve-pairing"></a>

#### 首次安装可选的两种方式

**Valve 配对（实验性）** 适合还没装 SurfXR 的头显，需要 Windows OpenSSH 客户端和 SteamOS Devkit Client。此方式仍使用 SSH。只有可信电脑才应获得头显开发权限。

1. 在头显的“设置 → 系统”打开开发者模式，进入“开发者 → 配对新主机”（Pair new host）。
2. 在电脑的 SurfXR 中点“安装 → 安装到 Steam Frame → Valve 配对（实验性）”。点“从 Steam 安装工具”或“打开官方工具”。在 Devkits 页找到头显并点 Register，在头显上批准后回到电脑选中它。已注册的设备可直接选中。
3. 保持官方工具运行，回到 SurfXR 点“读取所选设备”。核对名称和 IP，选好网络，点“安装或更新并配对”。若首次连接弹出 SSH 主机指纹，请核对后确认。看到 SurfXR 配对成功后，按上方第 3 步连接。

目前只支持官方工具返回的局域网 IPv4 地址和 `steamos` 账户。若读取失败，可在官方工具中按头显 IPv4 地址添加设备后重新选择，或切换至手动 SSH。此功能尚待真机验证。[Valve 配对说明](https://partner.steamgames.com/doc/steamhardware/steamframe/loadgames)

**手动 SSH（默认）** 在头显上开启开发者模式和 SSH，在电脑上选择或输入**头显 IP**，选好网络，点“安装或更新并配对”。在 SSH 窗口核对设备并登录。默认用户为 `steamos`，也可填写 `用户名@头显地址`。

**查找和记住头显**。在手动 SSH 模式下，面板尝试解析 `frame.local`，也会列出最近一分钟向此面板发出查找请求的局域网地址。点“查找头显”可重试。首次安装时若列表为空，请直接输入头显 IP。请核对地址，选择候选项只会填入表单。配对成功后，点“上次配对”可恢复仍与信任记录匹配的地址和网络模式。使用自定义 SSH 用户时，请再填入用户名。

<details>
<summary>没有随附客户端、需要手动安装或想查看安装命令？</summary>

- 打开“高级选项”，粘贴配套 ARM64 包解压后包含 `release-manifest.json` 的文件夹路径。“预览安装计划”只在本机检查文件并显示命令，可以跳过。实际安装也会校验文件。
- 升级时请同时更新控制面板和 `frame-installer`，保留完整的 `frame-client` 和 DLL。手动入口为 PC 包内的 `Install-SteamFrame.cmd` 或仓库的 `scripts/Install-Frame.ps1`。手动安装后，请在 PC“设备”页核对并信任自己的头显。详见[安装入口](surfxr/docs/ONE_CLICK.md)。
- 主机名无法解析时，改填头显 IPv4 地址。安装成功但配对未确认时，在“设备”页查看信任状态。退出 SteamVR 后仍可使用桌面串流。

</details>

### 什么时候需要真机？

Steam Frame 运行基于 Linux 的 SteamOS，客户端使用 ARM64 版本。PC 上的 WSL 可以编译并运行离线测试。验证画面、转头延迟、手柄按键、眼动、声音和断线重连时，需要在头显运行对应版本的客户端并连接 PC。已安装配套版本的用户无需重复安装。

### 常用设置与日常操作

| 想调整什么 | 在哪里操作 |
|---|---|
| 自动画质建议 | 在 PC“设置 → 快捷设置 → 画面与性能”展开“根据串流表现推荐画质”。开始 VR 串流并积累有效数据后，按近期渲染、编码和估算网络耗时推荐画质。点“应用推荐画质”只调整分辨率和刷新率。建议码率仅供参考。新安装默认使用固定码率，已有用户可在“VR 码率”选择“固定”或“自适应”。 |
| 升级及配对 | 升级保留已信任设备和手动 IP。曾被旧版本清除的设备需要重新配对一次。 |
| 启动测速 | 统一连接认证后，串流前短暂测量 PC 到头显的下行速度。仅手动选择自适应时，测速才会影响 VR 起始目标。桌面和 VR 固定码率按设定值启动。 |
| 实时诊断 | 串流时打开 PC“统计”，查看渲染、编码、估算网络、解码、排队和头显帧率提示。可切换英文。 |
| 双向剪贴板 | 两端默认关闭。PC 在“设置 → SurfXR 功能 → 桌面串流”启用“键盘与鼠标输入”和“同步剪贴板文本”。在头显的桌面模式下，单击左手 `View` 打开设置，在“设备”中启用“同步剪贴板文本”。进入统一桌面串流后复制新文本，再到另一端粘贴。 |
| 解码恢复 | 启动器优先硬解。设备不可用或反复忙时，H.264 和 8 位 HEVC 在每路不超过 12,582,912 像素时可回退到软件解码。若帧率偏低，请先降低串流分辨率。 |
| 编码回退 | 桌面硬件 HEVC 初始化失败时尝试 H.264。统一 VR 在 NVIDIA 和 AMD 的 8 位 SDR 模式可重试 H.264。Intel VR 保留 oneVPL 的 HEVC 限制。 |
| 编码与显卡 | “画面与性能”可设置编码格式、编码预设、多遍编码和注视点串流。统一 VR 串流按显卡选择 NVIDIA NVENC、AMD AMF 或 Intel oneVPL。实际支持取决于显卡和驱动，AMD 和 Intel 仍待实机验证。 |
| 游戏声音与麦克风 | “快捷设置 → 声音”调整游戏音频，“高级设置 → 音频”选择麦克风。使用默认播放设备时，切换设备可跟随更新。退出时尝试恢复串流期间临时调整的静音状态和 Steam 麦克风增益。 |
| 性能和连接 | PC“性能”查看延迟分项。统一串流在已连接后遇到超时会尝试重连。头显播放积压时会跳过过期画面，保留尚未到播放时间的帧。 |
| 清晰度、帧率、码率、桌面显示器数量 | PC“快捷设置 → 画面与性能”；头显 `Stream` 也可修改配套的串流设置。VR 分辨率/帧率修改后需手动重启 SteamVR，码率可在串流中调整。 |
| 桌面访问权限和桌面声音 | PC“SurfXR 功能 → 桌面串流”；桌面服务运行状态在“安装 → 手动管理服务、驱动与防火墙”。 |
| 头显图像处理、设备和诊断选项 | SurfXR 的 `Image`、`Devices`、`Diagnostics`；小 HUD 的用法见下方[客户端小 HUD](#mini-hud)。 |
| 开机后准备桌面串流 | PC“快捷设置 → 启动与诊断 → 开机自动启动桌面串流服务”。它配置服务启动及登录后的托盘控制面板，需要管理员授权；立即使用仍需点击“启动服务”。 |
| Dashboard 登录自启动、日志级别 | PC“快捷设置 → 启动与诊断”。Dashboard 可独立在登录后启动到托盘；日志默认警告，调试级别显示详细信息，立即生效。 |
| 查看和断开桌面设备 | PC“设备 → 桌面与统一串流连接”显示设备、地址、桌面/VR/待机状态；“断开当前连接”保留配对，之后可从头显重新连接。不需要先启动 SteamVR。 |
| 隐藏或退出控制面板 | 有托盘图标时，关闭窗口只隐藏并继续串流；确认“完全退出”会先通知服务断开所有会话。此行为需要 Dashboard 和桌面服务一起更新；服务仍保持安装和运行。 |

剪贴板需要配套版本、Windows 桌面服务和支持后台剪贴板的头显图形会话。仅传输新复制的纯文本，单次最多 16 KiB。切到 VR 后暂停。开启期间复制的密码等敏感文本也可能同步。

<a id="controller-guide"></a>

### Steam Frame 手柄与内置菜单

串流时，**双击左手 `View`** 就能在电脑桌面和 SteamVR 之间来回切换。单击时，桌面模式下打开 SurfXR 设置，游戏中打开 SteamVR 仪表盘。

| 手柄操作 | 电脑桌面 | SteamVR 游戏 |
|---|---|---|
| 左手 `View` 单击 | 打开或关闭 SurfXR 设置 | 打开或关闭 SteamVR 仪表盘（叠加层） |
| 左手 `View` 双击 | 进入或返回 SteamVR | 返回电脑桌面 |
| 左手 `View` 长按约 0.8 秒 | 无操作 | 打开 SurfXR 设置 |
| 右手 `Menu` 单击 | 显示或收起虚拟键盘 | 显示或收起虚拟键盘 |
| 右手 `Menu` 双击 | 进入或返回 SteamVR | 返回电脑桌面 |

单击在松开约 0.35 秒后生效。要双击，请在第一次松开后 0.35 秒内再次按下同一个键。

**打不开 SteamVR 仪表盘？** 在头显的 SurfXR 设置中启用“设备 → VR 控制器”，并确认 SteamVR 保留了系统键绑定。SurfXR 会占用左手 `View`，其他按键的功能由 SteamVR 和游戏中的绑定决定。

#### SurfXR 设置与虚拟键盘

- 点虚拟键盘顶部的**“设置”**，可进入“串流”、“画面”、“设备”、“诊断”或“操作”。在桌面模式下，也可以将手柄射线移到屏幕下方的空白处，点控制条最右侧的“设置”。
- 点右上角的**“关闭设置”**，键盘会恢复到打开设置前的显示或隐藏状态。
- 要**从设置直接回到键盘**，请单击右手 `Menu`。等键盘出现后，再单击一次即可收起。

#### 连接与切换提示

首次连接、切换模式或恢复连接时，视野右下方会出现提示，完成后自动消失。进入 SteamVR 时，SurfXR 会在等待电脑就绪期间尽量保持桌面实时更新。切换画面时可能短暂黑屏。

**提示显示期间，单击右手 `Menu` 只会隐藏本次提示。** 如需使用键盘，等提示消失后再单击。若不想再看到提示，可在头显的 SurfXR 控制面板或串流内设置中关闭“诊断 → 浮层 → 切换提示”。此选项默认开启，与[性能小浮层](#mini-hud)相互独立。

#### 桌面操作与面板调整

在串流内打开 **设置 → 操作**，用左右箭头切换手柄示意图。Dashboard 里点 **操作 → 手柄示意图**。Steam Frame 显示桌面按键功能，Quest 2、Quest Pro、Quest 3 / 3S、PICO 4 和 PICO 4 Ultra 仅供查看布局。切换图片不会更改输入配置。

点 **高级按键设置**，用扳机点方向键、A/B/X/Y 或肩键，在关闭、左键、右键、中键之间循环。点 **恢复默认按键** 可重置这十个键。关掉“手柄控制电脑桌面”会停用桌面的鼠标操作，仍可使用 SurfXR 菜单。空闲约四秒后射线自动隐藏，移动或按键即可唤醒。设置面板独立于键盘，可用握把和摇杆移动、缩放。

Dashboard 顶部显示本地时间、当前串流网卡的无线频段和头显、左手柄（L）、右手柄（R）的电量。串流内设置还可查看 VR 网络耗时估算。加号表示充电，红色表示电量不超过 15%，`--` 表示数据不可用。

先用手柄射线对准目标。下表列出默认操作。

| 想做什么 | 如何操作 |
|---|---|
| 左键点击或拖动 | 扣动任一扳机，按住并移动手柄可拖动。按肩键、右手 `A` 或左手方向键 `↓` 也能点击。 |
| 右键点击 | 按右手 `B` 或左手方向键 `←`。按下摇杆默认为中键，可在“操作”中改回右键。 |
| 连续滚动 | 射线指向桌面，松开握把，上下推摇杆。轻推慢滚，推到底快滚。“操作”里可分别开关纵向和横向滚动，横向滚动默认关闭。 |
| 整页翻动 | 在支持翻页的应用中，点虚拟键盘上的 `PGUP` 向上翻页，或点 `PGDN` 向下翻页。 |
| 切换或贴靠窗口 | 在虚拟键盘上点“切窗”切换窗口，点“靠左”或“靠右”将当前窗口贴到屏幕一侧。 |
| 移动或倾斜面板 | 对准桌面、键盘或设置面板，握住握把，移动或转动手柄后松开。也可按住扳机拖动桌面底部的移动条。 |
| 调整面板距离或大小 | 用握把抓住面板后，上下推摇杆调远近，左右推调大小。斜推时以幅度较大的方向为准。 |
| 调整桌面大小或曲率 | 指向屏幕下方的空白处唤出控制条，再对准屏幕上方的“大小”或“曲率”，按住扳机横向拖动。 |

桌面下方的四个按钮从左到右是“重置”“键盘”“关闭”“设置”。点“关闭”会隐藏当前屏幕。要恢复显示，请在虚拟键盘顶部点对应的“采集屏幕”按钮（编号 1 至 4）。只有电脑提供的显示器才有画面。

键盘底部可选“空间固定”“左手跟随”或“右手跟随”。键盘跟随一只手时，用另一只手操作。如果打开 Steam Frame 系统菜单后手柄无法操作 SurfXR，请先收起系统菜单。

### 遇到问题时

| 现象 | 先检查 |
|---|---|
| 找不到 PC 或一直连接中 | PC 控制面板是否运行、所选链路和地址是否正确、设备是否已信任、防火墙规则是否已添加。更换 PC 安装目录后，重新从新控制面板添加规则，再运行 `Find PCs`。 |
| 桌面没有画面 | PC“安装 → 手动管理服务、驱动与防火墙”中的桌面服务是否运行；查看头显状态卡的错误及建议，再选择 `Desktop` 重连。 |
| 桌面可用，但 SteamVR 黑屏或启动失败 | 查看 PC SteamVR 状态、SurfXR 驱动注册及头显错误提示；修正后再次选择 `SteamVR`，也可先继续使用 `Desktop`。确认 PC 与客户端来自配套版本。 |
| 卡顿或画面延迟大 | 先降低码率，确认链路稳定；再调整分辨率或帧率并重启 SteamVR。使用 HUD 观察变化，避免一次改变多个设置。 |
| 没有声音或应用收不到麦克风 | 检查 PC 的桌面声音/音频设备设置、Windows 和头显音量及静音状态。使用默认 Steam 麦克风路由时，在游戏或语音应用中选择 `Steam Streaming Microphone` 输入。 |

升级时使用完整配套包，重新运行 PC 安装和 Frame 安装/更新流程；不要混用新旧 DLL 或仅替换单个程序。Frame 卸载菜单中的普通卸载保留设置，“完全卸载”会删除设置、布局和日志，不能当作日常重连步骤。若问题仍存在，请附上实际运行的 PC/Frame 版本、复现步骤和错误信息，按下方[报告问题](#report-problems)的说明提交。

## 从这里开始

| 你的目标 | 入口 |
|---|---|
| 我只想安装并使用 | [使用指南](#user-guide) |
| 我想了解实用功能和手柄操作 | [功能介绍](#user-features)、[手柄按键与内置菜单](#controller-guide) |
| 我想提需求，让自己的 agent 改 | [怎样写需求、提示词与验收条件](surfxr/docs/REQUESTS.md) |
| 我是接手项目的 agent | [面向 Agent 的维护入口](#agent-guide) |
| 我第一次编译或参与贡献 | [首次开发](surfxr/docs/GETTING_STARTED.md)、[贡献流程](CONTRIBUTING.md) |
| 我要添加功能或定位代码 | [源码地图与功能扩展路径](surfxr/docs/DEVELOPMENT.md) |
| 我要判断修改是否可靠 | [测试与验收](surfxr/docs/TESTING.md) |
| 我要安装或打包 | [一键入口](surfxr/docs/ONE_CLICK.md)、[发布](surfxr/docs/RELEASE.md) |
| 我要公开仓库 | [首次开源准备](surfxr/docs/OPEN_SOURCE.md)、[来源声明](NOTICE.md) |

完整索引见[文档导航](surfxr/docs/README.md)或 [English documentation](surfxr/docs/README.en.md)。README、贡献与维护指南提供中英文版本，底层架构/工具合约使用英文；Issue、PR 和需求可以使用中文或英文。

## 能力与开发范围

- PC：SurfXR Dashboard、设备信任与设置、SteamVR 驱动、视频编码、桌面捕获/输入/音频及持久连接服务。
- Frame：SurfXR 原生 launcher、桌面/VR 切换、OpenXR/Vulkan 呈现、解码、追踪/触觉、音频/麦克风和本地设置 UI。
- SurfXR 扩展：注视区域图集、设备状态、边界/IPD、设置接受状态、桌面输入及流生命周期；两端一起维护。
- 开发与验证：Windows PC 构建、Linux/WSL 本地与 ARM64 交叉构建、CPU/隔离回环测试、显式 GPU fixture 和发布校验。

唯一网络后端是 SurfXR，产品版本为 1.0.0，底层协议修订为 21.0.0-dev14；20.14.1 的 VR 路径仍可显式选择。

PC 产品构建面向 Windows x64，Frame 发布面向目标系统的 ARM64。Linux x86_64 与 QEMU 可用于离线贡献；它们不证明头显运行兼容。具体功能、生命周期和当前 8-bit SDR 色彩合约见[架构](surfxr/docs/ARCHITECTURE.md)。

<a id="agent-guide"></a>

## 面向 Agent：怎样维护与添加功能

请先读取根 [AGENTS.md](AGENTS.md)，以及 [ARCHITECTURE.md](surfxr/docs/ARCHITECTURE.md)、[TOOLS.md](surfxr/docs/TOOLS.md)、[PROTOCOL.md](surfxr/docs/PROTOCOL.md)。再按 [Agent 维护指南](surfxr/docs/AGENT_GUIDE.md)执行完整工作流。

1. 检查工作树和基线提交，保留已有修改，确认本机环境和操作授权。
2. 把需求整理为可观察行为，说明拥有模块、责任、受影响接口及验证计划。
3. 按[开发指南](surfxr/docs/DEVELOPMENT.md)在现有 owner 内实现；SurfXR 扩展同步维护 PC/Frame，配置变更覆盖迁移。
4. 使用已有工具，产物放根 `build/`；保持 500 行限制、协议字节、接受序号、有界队列、帧关联和资源生命周期。
5. 按[测试指南](surfxr/docs/TESTING.md)提供实际证据，明确区分源码/构建、CPU/回环、离屏 GPU、实机与佩戴验收。
6. 更新文档，完成必要检查，选择性提交，并交付提交 ID、未验证项和人工验收步骤。

可直接给 agent 这段提示词：

```text
请在当前仓库实现需求：【填写场景、当前行为、期望行为和验收条件】。
先阅读 AGENTS.md 和 surfxr/docs/AGENT_GUIDE.md 要求的架构、工具、协议文档。
保留无关修改，先说明 owner、受影响接口和验证计划，再完成实现与必要检查。
遵守 DEVELOPMENT.md 与 TESTING.md，更新相关文档，提交连贯且验证过的改动。
本次授权本地编辑、构建和离线测试；部署、服务变更、设备连接与发布另行约定。
最后给出行为变化、测试证据、未覆盖项、人工验收步骤和提交 ID。
```

填写需求及修改授权范围的方法见[完整模板与示例](surfxr/docs/REQUESTS.md)。没有头显也能贡献，但应明确留下待设备验收的项目。使用 agent 的贡献与手写贡献采用同样的[审查标准](CONTRIBUTING.md)。

## 目录

- `surfxr/pc/surfxr-server`：完整的 SurfXR Cargo 工作区、PC 驱动源码、资源、打包工具及 OpenVR SDK 子模块。
- `surfxr/pc/desktop`、`pc/daemon`：Windows 桌面捕获、输入、编码、服务和持久连接编排。
- `surfxr/frame`：Steam Frame 客户端、原生启动器、OpenXR/Vulkan、硬件解码和本地 UI。
- `surfxr/shared/surfxr`：两端共用的 SurfXR 编码、流、认证、FEC 和扩展。
- `surfxr/tests`：离线与隔离回环测试。`surfxr/docs`：架构、维护和操作文档。

客户端程序、服务、配置和安装目录使用 `surfxr-*` 名称。内部 `surfxr` 命名空间和 `surfxr/*.hpp` 公开头文件是稳定的模块接口；唯一网络后端是 `surfxr`。PC 端仍名为 SurfXR。

<a id="mini-hud"></a>

## 客户端小 HUD

在 Dashboard 或串流内设置的 `Diagnostics` → `Overlays` 打开 `Mini HUD`，VR 串流时默认在右上角常显 FPS 和延迟。“性能浮层”独立显示当前码率、目标帧率、画质和延迟分项。在“诊断”页启用“浮层快捷键”后，可在游戏中同时按下双摇杆切换性能浮层。默认关闭，以免干扰游戏绑定。

配套 PC 每秒提供游戏、合成、编码和估算网络耗时。超过 2.5 秒未收到更新，电脑分项显示 `--`。头显的“接收到解码”含接收与排队时间，统计区间存在重叠，请勿将分项直接相加。“详细统计”用帧间隔分布替换下方的注视图。画质旁的显卡建议按每眼像素数和目标帧率粗估，具体负载取决于游戏。

- `HUD content`：分别选择 FPS、延迟、帧间隔和解码耗时；全部关闭则隐藏小 HUD。
- `HUD layout`：调整横向位置（左 0 / 右 100）、纵向位置（上 0 / 下 100）和大小（50%–200%）。
- `HUD gaze`：打开仅注视显示后，看向小 HUD 区域约 80 毫秒显示，移开约 250 毫秒隐藏；区域标记可单独开关。需要有效眼动追踪，追踪失效时隐藏数据。关闭仅注视显示即可恢复常显。

这些设置只保存在客户端，重启后保留。FPS 统计新视频帧，帧间隔使用现有两秒窗口；`LAT UP->XR` 是追踪上传到 XR 提交的耗时，`DECODE` 是接收到解码输出的耗时，均不代表实际屏幕发光延迟。无有效数据时显示 `--`。

## 构建

PC 需要 Windows x64、Visual Studio 2022 C++ 工具、Windows SDK、CMake、Rust（工作区锁定工具链）和 Python 3。依赖下载和准备由 SurfXR 的 `cargo xtask prepare-deps` 管理。

```powershell
git submodule update --init --recursive
.\scripts\Build-PC.ps1 -PrepareDependencies
```

Frame 可在 WSL/Linux 本地构建或交叉编译 ARM64，详见 [WSL 构建](surfxr/docs/WSL_BUILD.md)。OpenVR SDK 由固定提交的 Git 子模块提供；先执行 `git submodule update --init --recursive`。OpenXR 头文件及系统库按文档准备。也支持显式选择 SSH 构建主机。`-BuildOnly` 仅编译和离线检查，不安装、不配对、不启动或停止用户服务。

编译、缓存、验证报告和打包暂存统一放在根目录 `build/`：PC 原生输出 `build/pc/native/Release`，PC 完整输出 `build/pc/surfxr_streamer_windows`，Cargo 缓存 `build/cargo`，WSL 客户端输出 `build/frame/<配置>`，SSH 构建报告 `build/reports/frame-ssh/validation.json`。便携 ZIP 和 Setup 安装包统一输出到 `release/`；`scripts/Build-PC.ps1 -Package -Setup -FrameArchive <客户端ZIP>` 同时生成两种 PC 包。详细用法见 [一键入口](surfxr/docs/ONE_CLICK.md)、[工具](surfxr/docs/TOOLS.md) 和 [发布](surfxr/docs/RELEASE.md)。

`scripts/Build-PC.ps1` 不自动完成 native CTest/Cargo 单元测试，具体命令见[测试指南](surfxr/docs/TESTING.md)。`scripts/Start-Frame.ps1 -NoStart` 仍可部署及配置服务，不等于 `-BuildOnly`。新贡献者优先使用本地 WSL 构建，只有明确要求时才在头显上编译。

<a id="report-problems"></a>

## 提需求、报告问题和验收

描述“在什么条件下，执行什么操作，现在发生什么，希望变成什么”，再列出正常、异常和回归验收项。版本请写实际运行的 PC/Frame 提交或发布包；源码已经改了不表示安装已更新。

可以使用 [功能需求模板](.github/ISSUE_TEMPLATE/feature_request.md)、[Bug 模板](.github/ISSUE_TEMPLATE/bug_report.md)和 [PR 模板](.github/pull_request_template.md)。不知道内部结构时使用[调查提示词](surfxr/docs/REQUESTS.md)，让 agent 先定位。日志、截图和附件先脱敏，不提交配对材料、密钥、用户配置或私人媒体。

验收时逐项记录预期与实际，并确认对应版本。构建通过不能证明画面、声音、输入或舒适性通过；历史 [VALIDATION.md](surfxr/docs/VALIDATION.md) 只支持它记录的提交。本次证据按[验收模板](surfxr/docs/TESTING.md)提供。

## 来源、许可与公开准备

项目自有代码和文档采用 [GNU GPL v3 (GPL-3.0-only)](LICENSE)，版权署名为 `Copyright (c) 2026 F-19-F`。分发须遵守 GPL v3（含对应源码要求），并保留版权与第三方许可声明。

SurfXR、OpenVR、shader 及其他第三方组件保留各自的许可证和署名，详见 [NOTICE.md](NOTICE.md)。GPL-3.0-only 不替代这些第三方条款；发布准备见[开源准备检查](surfxr/docs/OPEN_SOURCE.md)。

GitHub Actions 提供 **Build only**（仅构建）和 **Build and publish release**（自定义版本、选择 pre-release 并发布）；使用方法见[发布指南](surfxr/docs/RELEASE.md#github-actions)。
