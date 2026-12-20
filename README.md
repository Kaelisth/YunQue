# 云阙 · 踏云 ｜ YunQue

[![落日下的天廊与云海，Blender Cycles 渲染](Media/YunQue_Preview.jpg)](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_01_Causeway_4K.png)

[全部下载与校验](Checks/README.md)　·　[版本记录](CHANGELOG.md)　·　[素材署名](CREDITS.md)

**[下载自由探索工程 v2.0.1](https://github.com/Kaelisth/YunQue/releases/download/v2.0.1/YunQue_Explore_UE59_2.0.1.zip)**　·　[查看源工程](UnrealEngine/)　·　[版本说明](UnrealEngine/README.md)

在暮色中沿云海与朱柱间的弧廊前行。往左看是月轮与云海，往右是宫墙和莲花柱座。沿途可以随时停下转动镜头，或切到第一人称观察脚下的石面与衣甲。

[Windows 新手教程](Docs/Windows.md)　·　[下载图文手册 · 12 页](https://github.com/Kaelisth/YunQue/releases/download/v2.0.1/YunQue_UE59_Windows_Guide_2.0.1.pdf)　·　[源码与离线测试记录](UnrealEngine/Checks/Results.md)

### 第一次进入长廊

1. 安装 Unreal Engine 5.9 和兼容的 Visual Studio C++ 工具链，选项见[安装指南](Docs/Windows.md)。工程包含模型、贴图、声音和构建脚本，首次运行会在本机生成地图。
2. 将上方 ZIP **完整解压**到新目录，双击 `Verify_Windows.cmd`。若直接克隆仓库，请进入 `UnrealEngine` 文件夹。自测会静音运行并自动退出。
3. 确认本次 `Saved/YunQue_Runtime.txt` 有 `PASS`、`frames 830`、`failures 0` 和 `queries 2985`，再双击 `Play_Windows.cmd`。编辑关卡请用 `Build_Windows.cmd`。

| 移动 | 疾跑 | 环视 | 切换人称 | 调整第三人称距离 | 退出 |
| :---: | :---: | :---: | :---: | :---: | :---: |
| W A S D | 按住 Shift | 鼠标 | V | 滚轮 | Esc |

默认从第三人称开始。镜头推拉过程中再按一次 V 可以反向切换。活动范围限于栏杆与第一排莲座之间，两侧和两端均有边界。

Linux 用户请见[源工程说明](UnrealEngine/README.md)。在工程目录执行 `bash Verify_Linux.sh`，通过后执行 `bash Play_Linux.sh`。

> [!NOTE]
> 这里发布的是 C++ 源工程，运行需要本机引擎。仓库包含离线测试记录，UE 5.9 原生编译、引擎内画面与键鼠手感仍待实机验证。封面、静帧和短片来自 Blender 影视版。

## 镜头与场景

[下载 14 页镜头手册](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_Guide.pdf)　·　[在线观看手册](Docs/YunQue_Guide.pdf)　·　[下载 1080p 片段](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_FirstLook_1080p.mp4)

| 要做什么 | 下载 | 从哪里开始 |
| --- | --- | --- |
| 调整灯光、相机或渲染 | [Blender 工程 · 237 MiB](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue.blend) | 用 Blender 4.5 LTS 打开，参阅[镜头操作说明](Docs/Blender.txt) |
| 修改参数并重新生成模型 | [制作源包 · 211 MiB](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_Workshop.zip) | 完整解压，按[重建说明](Docs/Workshop.md)操作 |
| 在虚幻引擎里编辑镜头 | [UE 5.9 镜头工程 · 474 MiB](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_UE59.zip) | 单独解压，按[关卡与序列说明](Docs/CinematicUE.md)生成资源 |

Blender 时间线为 24 fps，共 528 帧，时长 22 秒。下载的演示片段约 11.46 秒。下方为 Cycles 渲染图，点击镜头名称可下载 4K 原图。

| ![玄衣客回望](Media/YunQue_Pilgrim.jpg) | ![赤尊出云](Media/YunQue_Chizun.jpg) |
| :---: | :---: |
| [回望 · 第 245 帧](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_02_Pilgrim_4K.png) | [破云 · 第 486 帧](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_03_Chizun_4K.png) |

## 来源与许可

参考 [Kimi K3.1 Pro 的《天宫之战》演示](https://www.kimi.ai/blog/kimi-k3-1-pro)。[MIT 许可证](LICENSE) · [完整署名、素材来源与许可](CREDITS.md)

月面采用 [Solar System Scope 的 8K Moon](https://www.solarsystemscope.com/textures/)，依据 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 使用，场景中调整了球面映射、方向、色调与大气透射率。
