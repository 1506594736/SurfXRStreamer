# 双端语言与品牌维护

PC 控制面板与 Steam Frame 默认简体中文，提供简体中文和 English 两个选项。原有英文选择继续生效，旧版自动选择、缺失或无效的配置使用简体中文。两端独立保存，PC 使用 dashboard-ui.json，头显控制面板与 GTK 启动器共用 surfxr-client/ui-language。切换语言无需重新配对。头显各进程每秒最多读取一次语言偏好，无需读取 SteamVR 日志。

连接失败原因和恢复建议在显示时翻译。设备名、地址、错误代码与原始日志保留原文。性能浮层的视频码率按最近两秒提交的新画面负载计算，重复提交不重复计入字节数。电脑处理与网络耗时合并显示。总延迟从本机上传追踪到 XR 提交，预计显示为单独的预测值。

SurfXR 只提供当前一个产品协议。头显不再提供协议切换，新建连接和公开客户端/Viewer CLI 仅使用当前协议；保存过的历史版本配置自动迁移到当前版本。历史 wire 解码/回归向量保留，不作为可选择的产品协议。

显示名称统一为 **Dynamic Foveated Streaming／动态注视点串流**。设置键、IPC 字段和协议能力标识保持原字节，不因 UI 名称更换而迁移。

Frame 使用 Pango/Cairo 做 UTF-8 排版与字形渲染。内嵌的 OFL 字体子集经进程私有 Fontconfig 注册，不修改系统字体，不依赖头显预装中文字库。VR 设置和键盘使用同一字体绘制中文、拉丁字母和数字。高频性能浮层保留原始 ASCII 路径。字形缓存为有界 alpha 遮罩。文字和按钮统一按实际墨迹边界测量，扣除 Pango bearing/行高留白，不再按原英文长度、UTF-8 字节数或估算列宽居中。Dashboard 根据实际文字宽度居中及裁剪，截断不拆分 UTF-8 字符。

字体来源：[Noto Sans CJK SC 2.004](https://github.com/notofonts/noto-cjk/tree/Sans2.004)，原始 `Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf` 的 SHA-256 为 `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`。保留 Adobe 版权与 SIL OFL 1.1，将子集重命名为 SurfXR UI Sans。重建前将原始字体放入根 build/deps/fonts，安装 fontTools 4.58.0，然后在根运行：

```powershell
python scripts/fonts/subset_font.py build/deps/fonts/NotoSansCJKsc-Regular.otf
```

子集包含词表所需中文、ASCII 与省略号。更改词表必须同步重建；原始字体哈希不匹配则拒绝。CMake 将字体嵌入现有二进制，源码清单包含 .otf；发行包和原生安装器保留字体许可证。

项目早期的界面标签、帮助文本、私有设置类和函数、测试标签现统一为 SurfXR。测试中保留的 ALVR 字样只用于准确验证既有 wire magic、认证域和密码学参考向量；旧配置 `EVO_VIDEO` 与既有 IPC `evo_video_controls` 是兼容契约，私有成员使用新名称。不要通过改测试期望值掩盖协议变动。上游署名、许可证、依赖网址和历史来源说明继续保留。

本次无新增运行时内部适配；语言与字体均采用公开 OS/库 API。语言测试覆盖中文默认值、英文切换、未知地址保持不变及真实中文像素缓存一致性；离线预览与佩戴验收仍需分别记录。

新增头显界面用语时，维护 `frame/ui/interface_zh.hpp`。字体生成脚本会同时读取该文件与 `translations_zh.hpp`。重新生成字体后，CMake 会在下次构建时更新内嵌数据。PC 新增界面译名保存在 `dashboard/src/locales/zh-CN-interface.json`。

## Public validation

Current keyboard/menu/reset ownership is in [ARCHITECTURE.md](ARCHITECTURE.md). Run the language, glyph and UI checks in [TESTING.md](TESTING.md) against the selected public commit.
