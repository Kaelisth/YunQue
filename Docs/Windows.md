# 在 Windows 上运行《云阙 · 踏云》

[下载 2.0.1 自由探索工程，约 335 MiB](https://github.com/Kaelisth/YunQue/releases/download/v2.0.1/YunQue_Explore_UE59_2.0.1.zip) · [打开 12 页图文手册](YunQue_UE59_Windows_Guide_2.0.1.pdf) · [返回项目首页](../README.md)

**第一次双击 `Verify_Windows.cmd`，自测通过后双击 `Play_Windows.cmd`。** 这是虚幻引擎 5.9 的 C++ 源工程。首次启动会在本机编译代码、导入素材并生成关卡。之后仍需保留引擎和工程目录，包内没有独立游戏 EXE。

## 1. 安装引擎和编译工具

新装建议用 Windows 11 x64、32 GB 内存、8 GB 或更大显存的独立显卡和最新稳定版驱动。工程默认使用 DX12、SM6、Lumen 和 Nanite。可按 150 至 200 GB 空闲空间规划安装与缓存，实际容量以安装器为准。[查看图形功能要求](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-and-software-specifications-for-unreal-engine?application_version=5.9)

1. 从 [Epic 官网](https://www.unrealengine.com/zh-CN/download) 下载启动器，安装并登录。进入「开发 → 工具」找到 Unreal Engine。若界面显示「虚幻引擎 → 库」，在「引擎版本」旁点加号。展开版本号，安装 **5.9.x 正式版**。记下直接包含 `Engine` 文件夹的安装路径。
2. 安装 [Visual Studio Community 2026](https://visualstudio.microsoft.com/zh-hans/downloads/)。已有安装可打开 Visual Studio Installer，点「修改」。在「工作负荷」勾选「使用 C++ 进行游戏开发」和「使用 C++ 进行桌面开发」。Epic 完整开发环境还包含「.NET 桌面开发」和「.NET 多平台应用 UI 开发」。
3. 在「单个组件」确认选了 **适用于 x64/x86 的 MSVC v14.50** 和 **Windows 11 SDK 10.0.26100.x**。VS 2026 还需 [.NET 10 SDK](https://dotnet.microsoft.com/zh-cn/download/dotnet/10.0)。安装完成后按提示重启。

> [!IMPORTANT]
> [Epic 的 5.9 兼容性表](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.9) 明确列出 **MSVC 14.51 不受支持**。VS 2026 18.10 及以上版本需额外勾选 v14.50 LTSC。已有 VS 2022 17.14 和兼容的 MSVC 14.44.35211 或更高补丁版本，也可沿用。

## 2. 找到工程，运行第一次验证

- 下载上方发布包后，右键选择「全部解压缩」，解压到新的可写目录，例如 `D:\UEProjects`，打开 `YunQue_Explore_201`。
- 已经下载仓库的读者，直接打开 [UnrealEngine](../UnrealEngine/) 文件夹。

两种入口都会看到 `YunQue.uproject`、三个 Windows 脚本、`SourceArt` 和 `Tools`。保留全部文件，关闭已打开的本工程窗口，双击 **`Verify_Windows.cmd`**。工程使用引擎内置的 Python，无需另装 Python、Blender 或手工创建 Visual Studio 解决方案。

若提示 `Unreal Engine 5.9 not found`，在**放有三个脚本的文件夹**按 Ctrl + L，输入 `cmd` 后回车。把下方引号内的路径改成第 1 步记下的目录，保留英文双引号。

```bat
Verify_Windows.cmd "D:\Epic Games\UE_5.9"
```

| 命令窗口进度 | 接下来会发生什么 |
| --- | --- |
| `[1/3]` | 编译 Win64 编辑器模块 YunQueEditor。 |
| `[2/3]` | UE 导入模型、声音与贴图，构建材质和主关卡。首次编译着色器可能耗时较长，请勿重复启动。 |
| `[3/3]` | 静音窗口自动控制角色，完成 830 次固定时间步测试后自行退出。 |

**确认命令窗口没有报错**，用记事本打开本次生成的 `Saved\YunQue_Runtime.txt`。同一行应包含 `PASS`、`frames 830`、`failures 0` 和 `queries 2985`。只有窗口关闭或显示「按任意键继续」还不能判定通过。

## 3. 进入长廊

双击 **`Play_Windows.cmd`**。如需手动指定引擎，按上一步的方法运行以下命令。

```bat
Play_Windows.cmd "D:\Epic Games\UE_5.9"
```

单击画面取得控制。默认以第三人称远景开场，迈出第一步后镜头会拉近。可以沿左侧栏杆与第一排莲座之间的石道探索。两侧和两端有空气墙，斜向靠栏时会沿着边界移动。

| 操作 | 效果 |
| --- | --- |
| W / A / S / D | 按镜头方向前进、左移、后退、右移 |
| 按住左或右 Shift 移动 | 疾跑，松开 Shift 减速 |
| 移动鼠标 | 自由环视，无需按住鼠标键 |
| 轻按 V | 在第一、第三人称间平滑切换，过渡中再按可反向 |
| 鼠标滚轮 | 调整第三人称镜头距离 |
| Esc | 退出独立游戏窗口 |

想编辑场景时，关闭游戏并双击 `Build_Windows.cmd`，在编辑器中打开主关卡 `L_Promenade`。点工具栏的 Play 后单击视口，按 Shift + F1 释放鼠标。

## 4. 遇到问题

先复制本次日志再重试。后续启动会更新日志，重新验证会清除旧的自测报告。

| 现象 | 优先检查 |
| --- | --- |
| 编译失败 | 找命令窗口中第一条具体错误。检查 MSVC 版本、Windows SDK 和是否有本工程窗口占用文件。 |
| 素材导入中断 | 打开 `Saved\YunQue_Build.json`，查找 `error`。再到 `Saved\Logs\YunQue.log` 搜索 `[YunQue]` 或 `LogPython`。 |
| 自测失败或没有报告 | 保留命令窗口报错、运行报告和引擎日志。确认采用默认配置，并在新的完整解压副本中复试。 |
| 人物自动走动、没有声音 | 确认已退出 Verify 并打开 Play。单击画面，切换英文输入法。 |
| 画面卡顿 | 等待着色器编译结束。按 Esc 下方的波浪号键打开控制台，输入 `stat fps` 查看帧率，试用 `r.ScreenPercentage 75`，输入 `r.ScreenPercentage 100` 恢复。 |

发布前的[离线检查记录](../UnrealEngine/Checks/Results.md)列出了已检查的项目与限制。尚未完成 Windows UE 5.9 原生编译和实机试玩验证。自测采用预设输入并静音，画面、声音和键鼠手感请在 Play 中按[图文手册](YunQue_UE59_Windows_Guide_2.0.1.pdf)第 9 页逐项检查。
