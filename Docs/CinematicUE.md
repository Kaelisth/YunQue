# 云阙  /  The Celestial Causeway

Unreal Engine 5.9 桌面编辑器源工程。三处机位分别看向弧形长廊、玄衣客和破云的赤尊。工程还附带一条 24 fps、22 秒的镜头序列生成脚本。

**首次使用需要在本机生成资源。** 压缩包内提供 .uproject、FBX、贴图、声音、摆位与编辑器脚本。材质、关卡和序列由本机编辑器生成，包内没有预先编译的 .uasset 和 .umap。制作环境没有 Unreal Editor，已在 Blender 中回读 47 个 FBX，检查数据与 UE 5.9 公开 Python 接口。引擎内导入、着色器编译和画面仍需在本地验证。交付的短片和 4K 静帧均来自 Blender Cycles。

## 第一次打开

1. 将整个 YunQue 目录解压到可写的短路径，例如 D:\Art\YunQue。保留项目内的文件结构。建议先用 SSD，预留空间供编辑器生成着色器和派生数据缓存。项目面向支持 SM6 的桌面显卡，开启了 Nanite、Lumen 和虚拟阴影贴图。
2. Windows 双击 Build_Windows.cmd。Linux 运行 bash Build_Linux.sh。它们会启动工程并传递 -YunQueBuild。第一次生成请让编辑器完成资源扫描、FBX 导入、材质和着色器编译。大模型导入时可能暂时无响应。
3. 若引擎不在默认目录，设置环境变量 UE_EDITOR 指向 UnrealEditor.exe 或 UnrealEditor 可执行文件，再运行启动脚本。也可以直接打开 YunQue.uproject。在编辑器的“文件”菜单里选择“执行 Python 脚本”，运行 Tools/Build_YunQue.py。
4. 生成完成会尝试打开 L_Causeway 并切到预设机位。也可在内容浏览器打开 Content/YunQue/Maps，选中大纲中的 CAM_01、CAM_02 或 CAM_03，右键选择“驾驶”查看相机构图。转入自由浏览前先停止驾驶，避免意外移动相机。

单独双击 .uproject 会从空白入口开始。脚本只在明确调用时生成资源。使用工程内的 Python Editor Script Plugin、Editor Scripting Utilities、Sequencer Scripting 与 Level Sequence Editor。无需 pip 或额外 Python 库。

## 直接查看三维定格与动画

如需先检查几何、机位和动作，可直接打开 Stages 下的 OpenUSD 文件。无需先生成 UE 关卡。这四个文件共用 SourceArt 与 Stages/Data 中的资源，请完整解压。

| 入口 | 相机 | 内容 |
| --- | --- | --- |
| Stages/01_Causeway.usda | CAM_01 | 第 165 帧，云海长廊 |
| Stages/02_Turning.usda | CAM_02 | 第 245 帧，回身近景 |
| Stages/03_Guardian.usda | CAM_03 | 第 486 帧，赤尊与行金 |
| Stages/04_Flight.usda | CAM_Film | 第 1 至 528 帧，完整运镜与角色动画 |

使用 UE 时，可在“插件”中启用 USD Importer，按提示重启，打开 USD Stage 面板并载入其中一份 .usda。也可在兼容 OpenUSD 的工具里选择对应相机。场景按厘米计量，Z 轴向上。Data 里的二进制文件分别保存几何与动作，完整场景请从上表的 .usda 入口打开。

前三个定格使用 UsdPreviewSurface，保留 UV、法线、阴影光源和取景。双龙镜头含 14,470,656 个三角面。Stages/Check.json 记录 OpenUSD 的结构核验。Checks/Blender_USD_Readback.json 记录重新导入后的实际网格、三角面、相机及贴图情况。

第四份场景请用支持 UsdSkel 的软件以每秒 24 帧播放。选择 CAM_Film，从第 1 帧开始播放。相机会在第 213 和 276 帧切换。云海、月雾、行金、三盏轮廓灯、玄衣客的 47 根骨骼和赤尊的 59 根骨骼均有动画。配乐通过 UsdMedia 引用源包内的 SW_Cloudsong.wav。Checks/OpenUSD_Flight.json 记录 528 帧相机和可见角色的逐帧骨骼比对，以及从 7 个时间点提取的变形网格检查。Checks/Blender_Flight_Readback.json 记录在空白 Blender 场景中重新导入后抽查的 13 帧相机数据。

实测 Blender 4.5.9 的 USD 导入器会使用线性蒙皮，月雾和龙身轮廓光也会与定格略有差别。需要在 Blender 里继续制作时，推荐打开单独交付的 YunQue.blend。

各软件对双四元数蒙皮、隐藏物体、相机景深、动画材质和 UsdMedia 声轨的支持有差异。若读入时有“仅可见对象”选项，请取消勾选，以免遗漏从第 276 帧出现的赤尊。场景中没有声音时，可把 WAV 的开头放在第一帧。用虚幻的原生工具编辑镜头时，请用本项目的生成脚本创建 L_Film 和 LS_YunQue。画面色彩、反射与最终声音以随附的 Cycles 渲染和 MP4 为准。

## 选择场景

| 关卡 | 对照帧 | 编辑器入口 |
| --- | --- | --- |
| L_Causeway | 第 165 帧，云海、月轮和丹楹 | Tools/View_Causeway.py |
| L_Turning | 第 245 帧，玄衣客与斗笠 | Tools/View_Turning.py |
| L_Guardian | 第 486 帧，双龙与大殿 | Tools/View_Guardian.py |
| L_Film | 0 至 527 帧，三段连续镜头 | Tools/View_Film.py |

以上脚本都在本工程内通过“执行 Python 脚本”使用。前三个关卡各自保留静态姿态，便于布光、构图和检查模型。只需要这三处机位时，可执行 Tools/Build_Still_Levels.py，或在启动参数中同时加入 -YunQueBuild -YunQueStillsOnly。

动画要先打开 L_Film，再双击 Content/YunQue/Cinematic/LS_YunQue。开启 Sequencer 的“将视口锁定到摄像机切换”并播放。序列使用关卡中的实际对象。播放范围右端为 528，不含这一帧。第一帧从 0 起算，对应 Blender 第 1 帧。切换机位的时间为第 212 和 275 帧。音轨从第 0 帧开始，也可以从 SourceArt/Sound 取出原始 WAV。这里没有战斗逻辑和玩家控制。

## 排查问题与再次生成

- 查看“输出日志”，筛选 [YunQue]。生成器将阶段、引擎版本、包围盒误差、材质槽和问题写入 Saved/YunQue_Build.json。
- 打开任一生成的关卡后，执行 Tools/Review_Level.py。它会核对当前关卡的网格数量、材质分配、相机或切镜、声音轨道，并将差异写入 Saved/YunQue_Review_关卡名.json。检查不会切换场景或移动对象。
- 状态 complete 表示脚本已经完成关卡与序列生成。请再查看 warnings 和引擎着色器编译状态。presentation_levels 表示三处机位已生成。若有 error，动画阶段未完成。stopped 表示还需解决导入或关卡生成错误。
- 先保存自己的修改并退出 Play In Editor。已写入 Saved/YunQue 标记的关卡会被保留。脚本复用同路径的模型和材质。若要彻底重建，请把原包解压到新目录运行，保留之前工程作为备份。
- FBX 单位为厘米，使用原始 XYZ 轴、缩放 1、导入法线。项目配置指定传统 FBX 入口。场景表中的 Transform 已采用 Unreal 世界坐标。若日志报告轴向或尺度错误，请检查引擎是否使用了不同的 Interchange 设定。请勿额外旋转 90 度或再次缩放 100 倍。
- 动画轨道使用两个带骨架的 FBX。人物覆盖 528 帧，主龙从 Blender 第 276 帧开始，共 253 帧。位移已经写入骨骼，演员放在世界原点。envelopes.json 提供根据骨骼运动计算的可见范围。若动画导入受阻，可先使用三个静态关卡。
- 如果切到其他机位，局部云层可能显出边缘。将 Outliner 中三个 Updraft 曲面隐藏后再重新摆位。远景、月面和云海各用独立网格，Sky gain 调整天空亮度。月轮网格的 Custom Primitive Data 第 0 项控制经过的薄雾，数值越大，月轮越淡。原片使用 Cycles，UE 曝光、灯光单位、皮肤变形和反射会有差别。调色时可对照 4K 图，以后处理体 Dusk_Grade 的手动曝光为起点。
- 俯视整个工程时，远端楼阁密度会变化。这是为三个机位设计的透视调整。适合镜头布置和资产编辑，地面未制作玩法碰撞与寻路。

## 文件索引

| 目录 | 用途 |
| --- | --- |
| SourceArt/Meshes | 45 个静态 FBX，包含建筑、天空、角色定格和远景金龙。28 个网格请求 Nanite |
| SourceArt/Motion | SK_Pilgrim 与 SK_Chizun，含网格、骨骼和烘焙动作 |
| SourceArt/Scene | 1,903 个建筑对象的变换，三个机位、528 帧相机数据、灯光、表面参数、运动范围 |
| SourceArt/Textures | 26 张贴图。法线贴图按 OpenGL 导出，导入时翻转绿色通道 |
| SourceArt/Sound | SW_Cloudsong.wav，原始立体声混音，48 kHz |
| Content/Python/yunque | 资源导入、89 个材质图、布局和序列生成 |
| Stages | 三份定格、一份动画及共享的 .usdc 图层 |
| Reference | 三个机位的缩略参考图 |
| Checks | 逐项散列和 FBX、USD 回读记录 |

在系统终端运行 python Tools/Verify_Sources.py 可校验原包源文件。只使用 Python 3.9 及以上版本的标准库。脚本只读取文件，不启动引擎。修改过源文件后散列自然会变化。

素材、许可与月面署名请见 Credits.txt。SourceArt/Scene/materials.json 还保留了一个 Blender 备用体积云参数记录。虚幻工程使用另外 89 份表面定义和三层近景云。

## Quick start

Extract the entire folder. Run Build_Windows.cmd or bash Build_Linux.sh, or open YunQue.uproject and execute Tools/Build_YunQue.py from the editor's File menu. For the animation, open L_Film first and then LS_YunQue. Enable camera cuts in Sequencer. Look for [YunQue] in the Output Log and check Saved/YunQue_Build.json. You can also inspect the three static compositions or the animated Stages/04_Flight.usda with an OpenUSD viewer supporting UsdSkel. Choose CAM_Film, frames 1 through 528, at 24 fps. Keep the whole folder structure intact. The source library has been checked in Blender and OpenUSD. Native engine generation and rendering require Unreal Editor 5.9 and have not been run in the production environment.
