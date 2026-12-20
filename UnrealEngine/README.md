# 云阙 · 踏云　2.0.1

**虚幻引擎 5.9　｜　单人自由探索　｜　Windows x64 / Linux x86-64**

请把压缩包完整解压到**新的可写目录**，保留旧工程。第一次建议先运行 **`Verify_Windows.cmd`** 或 **`bash Verify_Linux.sh`**，等待测试窗口自动退出。通过后运行 Play 即可自由探索。想调整场景时运行 Build。

这一版修正了沿栏斜跑时的滑步、急转时靴尖与衣带穿入栏座、贴墙环视时人物被挤出画面，以及连续按 V 时偶发的漏切换。人物和巨龙可以从姿态数据延迟就绪的情况中恢复。动画工程与本工程分开保存。

## 首次启动

1. 准备 Unreal Engine 5.9 编辑器和能为该版本编译桌面 C++ 游戏的工具链。Windows 需要相应的 Visual Studio C++ 游戏开发组件、MSVC 与 Windows SDK。Linux 需要该引擎匹配的 Clang 工具链、可用的图形桌面与 Vulkan SM6 驱动。
2. 关闭这个工程已打开的实例。保留解压后的全部目录，包括 `SourceArt`。项目描述文件已启用编辑器自带的 Python Editor Script Plugin 和 Editor Scripting Utilities。构建使用引擎内置 Python，素材随包提供。
3. 运行下表中的启动文件。首次运行会编译 `YunQueEditor`，启动编辑器导入网格、声音和贴图，编译材质，生成关卡，然后切换到所选模式。首次着色器和 Nanite 构建可能耗时较长，请等第二个窗口打开。

| 目的 | Windows | Linux |
| --- | --- | --- |
| 直接游玩 | `Play_Windows.cmd` | `bash Play_Linux.sh` |
| 打开可编辑场景 | `Build_Windows.cmd` | `bash Build_Linux.sh` |
| 运行引擎自测 | `Verify_Windows.cmd` | `bash Verify_Linux.sh` |

如果引擎没有安装在常用位置，可将**包含 Engine 子目录的文件夹**作为第一个参数传入，也可以设置环境变量 `UE_ROOT`。以下两条命令分别适用于 Windows 命令提示符和 Linux 终端。

```bat
Play_Windows.cmd "D:\Epic Games\UE_5.9"
```

```bash
bash Play_Linux.sh "/opt/UnrealEngine-5.9"
```

这是 C++ 源工程。首轮构建在本机生成 `Content/YunQue/Maps/L_Promenade.umap` 及所需的 `.uasset`。随后可以双击 `YunQue.uproject`，或再次用 Play 脚本直接进入独立游戏窗口。Play 使用 UnrealEditor 的 `-game` 模式。包内没有预编译游戏程序。

## 操作

| 操作 | 效果 |
| --- | --- |
| 移动鼠标 | 左右自由环视，上下俯仰。无需按住鼠标键。第三人称原地环视时，双脚留在原地。 |
| W / A / S / D | 按镜头方向前进、左移、后退、右移。斜向移动保持速度。 |
| 按住左或右 Shift | 疾跑。松开后平滑减速。 |
| 轻按 V | 在第一、第三人称之间连续推拉。过渡中可再按一次反向，保留当前朝向。 |
| 滚动滚轮 | 第三人称拉近或拉远。推至最近并转到人物正面，可看面部、斗笠和甲片。 |
| Esc | 退出独立游戏窗口。在编辑器中按编辑器的快捷键规则结束试玩。 |

开场默认第三人称。稍候可以看见赤尊从左侧云海升起，也可立即移动。第一步会把远景带入常规跟随距离。鼠标和 V 随时可用。编辑器内请用 **Play**，然后单击游戏视口取得鼠标控制。**Shift + F1** 可释放编辑器里的鼠标。

沿栏杆和第一排莲座之间的石道行走。两侧空气墙相距 **17.09 米**。为了给摆臂、衣带和鞋尖留出空间，人物中心到每侧墙的最小距离为 60 厘米。左右可移动的净宽约 15.89 米。靠墙斜行会顺着边界滑动。廊道两端有横栏、角灯和独立的封口。沿出生位置的半径，从一端走到另一端约 **6.33 公里**。每一段飞檐下有一座风铃，栏边的地面星盘用一枚玉石标出这一段的位置。云海、门内及柱座后方只供观赏。

第一人称镜头停在眼睛前方。斗笠、发丝、面巾和上身在靠近时淡出，低头仍可看见手臂、衣摆与靴子。贴栏、仰视或连续切换时，镜头会缩短跟随距离，避免穿过地面与人物。

## 调整手感与画面

关闭工程后可在 `Config/DefaultGame.ini` 调整下列参数。建议先用默认值体验。超出范围的数值会被限制在允许区间内。控制参数出现非有限值时会采用对应的默认值。

| 参数 | 初始值 | 用途 |
| --- | --- | --- |
| `MouseDegreesPerCount` | 0.115 | 水平和垂直灵敏度 |
| `bInvertVerticalLook` | False | 设为 True 反转上下方向 |
| `MotionAmount` | 1.0 | 呼吸、步幅带来的镜头微动和侧倾。设为 0 可关闭这部分晃动 |
| `ViewTravelSeconds` | 0.515 | 常规切换达到约 99% 的时间。开场远景会稍长 |
| `bUseEntranceView` | True | 设为 False 可直接从常规第三人称距离开始 |
| `WalkSpeed` / `SprintSpeed` | 215 / 635 | 厘米每秒 |
| `FootstepGain` / `SoundscapeGain` | 0.85 / 0.78 | 脚步与环境音量 |
| `ReflectedLight` | 1.0 | 只照到人物的云海和石柱反射补光 |
| `bShowGuardian` / `bShowCourier` | True / True | 近处赤尊和远处金龙 |

默认按高画质桌面场景设置，使用 Lumen、虚拟阴影贴图、Nanite 和 TSR。动态模糊关闭。Windows 默认使用 DX12 / SM6。建议先用 16∶9 观察开场。若显卡吃紧，可在控制台输入 `r.ScreenPercentage 75`，恢复时用 `r.ScreenPercentage 100`。

## 编辑与构建

- 主关卡为 `/Game/YunQue/Maps/L_Promenade`。游戏模式是 `YQGameMode`，玩家由 `YQExplorer` 生成。相机由 Pawn 的 `CalcCamera` 输出。镜头、步态和衣饰使用同一套运动状态。
- `01_Promenade` 管理建筑、栏杆、地面、星盘和碰撞。请保留世界原点及单位缩放。修改排布公式后，在详细信息中执行 **Rebuild Walkway** 再保存。此操作会重建该 Actor 下的实例，先备份手动调整过的关卡。
- `02_Horizon` 管理天空、云海、月亮、两条龙和环境声。**Assemble Horizon** 可重新绑定天空资源。远天和月亮跟随视点平移。近云按长廊弧长定位，横移、环视和切换时可见视差。高低两层云各自缓慢流动。
- `Source/YunQue/Logic` 内含走廊几何、行走、镜头、角色姿态、视线响应和飞行动作读取。运行时代码只依赖引擎及本工程资源。编辑器导入入口是 `Tools/Build.py`。
- Play 快速启动会检查编辑器模块、生成标记及 171 个包文件。改过 C++ 后请先运行 Build。脚本复用已存在的材质、网格和关卡。Build 与 Verify 会尝试补回网格上丢失的材质引用，已有赋值会保留。给玄衣客更换材质时，请保留名称里的 `_Head_`、`_Torso_` 或 `_Body_` 分组，并保留控制遮罩的 `Visibility` 标量参数。修改原始素材后可在编辑器内重新导入。要完整重建，保留旧目录并在新的解压副本中构建。
- 打包桌面游戏前先完成一次 Build 和 Verify。配置已将 `/Game/YunQue` 加入始终烘焙目录，并将 `Content/YunQueMotion/Chizun.yqm` 所在目录按 UFS 随包暂存。请保留这两项，以便按路径加载角色、声音和飞行动作。

## 检查与排障

- 编译出错时，先看终端中第一条 UnrealBuildTool 错误，核对 5.9 版本、对应工具链和 SDK。若运行脚本前已直接打开空工程，请关闭后再运行 Build。
- 素材导入或材质编译中断时，查看 `Saved/YunQue_Build.json` 的最后一步及 `Saved/Logs/YunQue.log` 中的 `[YunQue]`、`LogYunQue` 和错误信息。FBX 按厘米导入，保留源 XYZ 轴，仅翻转 Y。项目显式选择传统 FBX 导入器。
- Verify 会编译编辑器模块，导入或检查资源，重新请求编译 100 份材质，对现有关卡做检查。请在支持渲染的图形桌面上运行。导入报告 `Saved/YunQue_Build.json` 的 `status` 应为 `complete`，`diagnostics.compiled_materials` 应为 100，`diagnostics.required_packages` 应为 171。
- 随后，Verify 使用 `-game -YunQueSelfTest` 启动独立实例，执行 830 次固定时间步更新。程序会检查移动、急停、贴墙、切换、控制器镜头、角色与赤尊的骨骼、材质遮罩，并分帧检查全部 575 个墙段接缝。完成后自动退出，结果保存在 `Saved/YunQue_Runtime.txt`。
- 通过时启动脚本会显示完整结果，含 `PASS`、`frames 830`、`failures 0` 和 `queries 2985`。如果失败，请结合终端信息和 `Saved/Logs/YunQue.log` 定位最后一步。自测使用默认的运动参数、预设输入和静音模式，鼠标实感与实际出声请在 Play 下确认。
- 可选的解压校验使用 Python 3.9 或更新版本，在工程根目录运行 `python Tools/Verify_Sources.py`。此项只读，主动修改源码或资源后哈希变化属于正常现象。
- 交付前的离线测试与已知限制见 `Checks/Results.md`。制作环境未安装 Unreal Editor，尚未完成真实 UE 编译、着色器构建、引擎内试玩或成品打包验证。素材来源及许可见 `Credits.txt`。
