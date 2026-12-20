# 云阙 · 制作源包

需要调机位、改灯光或直接渲染时，打开单独交付的 YunQue.blend。这个制作源包适合重新生成几何、改变柱廊参数、调整动作、重做贴图或拆分声音。26 张贴图、4 个龙首网格缓存、3 张近云深度表、3 张参考静帧和配乐都在包内。常规重建不需要联网、编译 C++ 或安装 Python 模块。

## 重建完整场景

生成脚本针对 Blender 4.5 LTS 编写，校验环境为 4.5.9。处理全片模型时请预留足够内存和磁盘空间。生成脚本在独立的 Blender 后台进程中运行。

- Windows 双击 Build_Windows.cmd。默认查找 Program Files 下的 Blender Foundation\Blender 4.5\blender.exe。若装在其他目录，请把 BLENDER_EXE 环境变量设为完整的 blender.exe 路径。
- Linux 运行 bash Build_Linux.sh。默认使用 PATH 中的 blender。也可以使用 BLENDER_EXE="/path/to/blender" bash Build_Linux.sh。
- 其他系统可在解压目录执行 blender --background --factory-startup --python-exit-code 1 --python Rebuild.py。

生成文件位于 Build/YunQue.blend。已有同名文件时依次使用 _02、_03 后缀。脚本会重新打开生成结果，核对嵌入文件、音轨长度、相机切换和龙的显隐。最后出现 [YunQue] Done 表示通过。内嵌的 Gallery 只供对照，源代码改动后请按需自行更新 gallery 里的三个 JPG。

## 改动从哪里开始

| 目标 | 文件 | 控制项 |
| --- | --- | --- |
| 弧廊总形 | src/geo.py、causeway.py | R 为半径，STEP 为柱距。BAY 跨四个柱距，BAY_IDS 决定结构重复次数 |
| 莲座与朱柱 | src/columns.py | base、flower_ring、scrollring、shaft、corbel |
| 格门、勾栏和楼阁 | src/screens.py、rail.py、roofs.py | 门格、栏板、瓦檐和远处透视修正 |
| 表面与光线 | src/palette.py、firmament.py | PBR 参数、材质图、球面月轮、天光和反射余量 |
| 玄衣客 | src/traveler.py、pilgrim_motion.py | 斗笠、鳞甲、飘带、摆腿、落脚、回身 |
| 骨骼和蒙皮 | src/rigging.py | 骨架生成、局部变换、逐帧曲线 |
| 赤尊 | src/loong.py、serpent.py | 头部雕刻、牙齿、眼睛、鬃须、鳞片与 44 段脊柱 |
| 行金 | src/solstice.py | 金龙、流丝和远景表演 |
| 云海 | src/veil.py、mist.py | 三层带深度的近景云与备用体积云 |
| 镜头和色彩 | src/staging.py、finish.py | 跟焦、升降、俯仰、焦距、边光和后期合成 |
| 装配与发布 | src/build.py、publish.py、node_layout.py | 集合、时间线、打包、画廊与节点排布 |

测量单位为米。缩放宫殿或移动第三台相机后，请一并检查三叠云的空间位置。远景楼阁和深度云层为选定镜头作过处理。场景的三个参考帧为 165、245、486。

## 独立渲染

打开生成的工程，输入帧号后按 F12。也可用后台渲染脚本。以下命令为 Bash 示例，先切换到本包根目录。Windows 可在 PowerShell 中用 $env:W="1920" 等形式设置环境变量。

~~~sh
W=1920 FRAMES=165,245,486 SAMPLES=24 MB=0 OUT=Build/Stills \
  blender -b Build/YunQue.blend --python-exit-code 1 -P src/render.py
~~~

FRAMES 支持逗号分隔的帧号和闭区间，例如 213-275。W 指定宽度，按 16∶9 计算高度。BITS 设为 16 可保留 16 位颜色。MB=1 开启动态模糊，切点两侧自动关闭。现有完整同尺寸 PNG 将被跳过，指定 OVER=1 才重渲同名文件。重新调色或修改模型时，推荐另选输出文件夹。

正式短片的固定开场使用同一三维场景分层渲染，分别计算静止建筑、逐帧人物及其投影倒影、流动天空和远近云海，再合成。这里的 render.py 直接渲染完整场景，各帧采样和细部反射会有差异。正式静帧直接来自完整场景。

## 分镜渲染与合成

Film.py 适用于较长时间的批量制作。它从系统 Python 启动 Blender，再由 FFmpeg 合成带三段章节标记的 MP4。运行完整流程前请预留渲染时间和空间。默认输出目录为 Build/Film。下面的第一条命令只显示计划。

~~~sh
python3 Film.py all --plan
python3 Film.py opening --scene Build/YunQue.blend
python3 Film.py middle
python3 Film.py finale
python3 Film.py check
python3 Film.py encode
~~~

- all 顺序执行全部阶段。也可以把 opening 拆成 architecture、performer 和 sky。后两个镜头会各自从原场景直接渲染。
- --blender 选择 Blender 4.5 的可执行文件，--threads 设置渲染线程数，--samples 设置运动机位的采样上限。用 --folder 可指定新的缓存目录。默认查找 Build/YunQue.blend，若修改的是其他版本，请在各画面阶段指定 --scene。
- 已生成的帧会被复用。中断后，再次运行相同阶段可续渲。模型或机位变更时请指定新的 --folder。开场的画幅、裁切范围和分层遮罩专门适配了交付的 01 号相机，支持 2560 × 1440 与 1920 × 1080。在上述命令添加 --width 1920 可以制作较小的版本，每一种尺寸请使用独立文件夹。若修改运动轨迹或画幅，建议直接使用 render.py。
- check 检查帧序列和母带的文件头。encode 需要系统 PATH 中的 FFmpeg 支持 libx264，保留原始 MP4 时请另选输出位置。图像的目录结构见 Film.py。采样和光线缓存不同会带来细小差异。
- 如需在暗背景上观察甲片和斗笠，可用 blender -b Build/YunQue.blend --python-exit-code 1 -P src/portrait.py。灯光习作写入 Build/Studies，不会改写 .blend。可用环境变量 VIEWS 选择 Pilgrim、Song、Lotus、Pauldron、Wind、Reeds 中的一个或多个，以英文逗号分隔。

## 查看灯光习作

Studies 提供从场景原始模型渲染的 PNG 大图。Pilgrim 展示全身，Song 聚焦肩甲、斗笠和颈间红绢，Lotus 呈现背部饰物，Reeds 展示帽檐编织。Stone 单独取出近景须弥座与朱柱，用侧光观察石雕起伏。拍摄临时改变了背景和灯光，未写入主场景。

~~~sh
VIEWS=Pilgrim,Song,Lotus,Reeds W=1096 SAMPLES=28 BITS=16 \
  blender -b Build/YunQue.blend --python-exit-code 1 -P src/portrait.py
W=1096 SAMPLES=28 BITS=16 \
  blender -b Build/YunQue.blend --python-exit-code 1 -P src/stone_study.py
~~~

## 向 Unreal 导出

src/export_scene.py 在独立后台进程里拆分场景，创建 FBX、贴图和 JSON。先指定 EXPORT 为新的空目录，避免覆盖以前的源包。脚本不会将临时合并的几何存回 .blend。

~~~sh
export EXPORT=Build/SourceArt
blender -b Build/YunQue.blend --python-exit-code 1 -P src/export_scene.py
blender -b --factory-startup --python-exit-code 1 -P src/fbx_envelope.py
blender -b --factory-startup --python-exit-code 1 -P src/fbx_readback.py
~~~

导出脚本也会把总混复制为 Sound/SW_Cloudsong.wav。需要套用 UE 自动生成器时，先解压一份新的 YunQue_UE59.zip，将调整后的 SourceArt 放入副本。引擎脚本按名称和材质元数据匹配模型，若更改了资源命名、角色层级或镜头分段，也要相应修改导入脚本。原包校验和只适用于原始交付。

## 生成 OpenUSD 定格与动画

在同一终端中完成前一节的导出，再执行以下三条命令。它们使用 Blender 4.5 内的 pxr 模块，读取上面指定的 EXPORT 文件夹。默认在 SourceArt 的同级创建 Stages。已有同名场景时，请先把 STAGE_OUT 指向另一个空目录。场景依赖 SourceArt/Textures 里的贴图，移动时请保留相对位置。

~~~sh
blender -b Build/YunQue.blend --python-exit-code 1 -P src/stage.py
blender -b --factory-startup --python-exit-code 1 -P src/stage_audit.py
blender -b --factory-startup --python-exit-code 1 -P src/stage_readback.py
~~~

第一步按帧取出已变形的模型、相机与灯光，将共享几何库写到 Stages/Data。第二步用 OpenUSD 逐项检查组合、面数、材质绑定、外部路径、相机及标准兼容性。第三步在干净场景再次导入三个文件，比较相机、网格、UV 与贴图。报告保存在 Stages/Check.json 与 Build/Checks/USD_Readback.json。

要制作连续运镜的第四份 .usda，在同一终端续跑以下两条命令。请沿用前三个定格的 EXPORT 和 STAGE_OUT，保持物体、骨骼及材质的名称和顺序一致。

~~~sh
blender -b Build/YunQue.blend --python-exit-code 1 -P src/flight.py
blender -b Build/YunQue.blend --python-exit-code 1 -P src/flight_audit.py
~~~

flight.py 沿用共享库中的网格拓扑、UV 与材质，写入两套 UsdSkel 骨架、原始绑定姿态、逐帧动作、运镜、云层、灯光以及 UsdMedia 音轨引用。flight_audit.py 重新打开 04_Flight.usda，对比相机和骨骼的逐帧变换，还在 7 个时间点比较所有可见骨骼网格的顶点。报告位于 Build/Checks/Flight.json。播放时选择 CAM_Film，按每秒 24 帧播放第 1 至 528 帧。各软件对预览材质、双四元数蒙皮、可见性和声轨的支持程度会影响结果。

## 声音工程

score 中的 6 份 WAV 起点一致，均为 48 kHz 立体声，长度 1,056,000 个采样点。五条工作分轨使用 32 位浮点数。总混为加过抖动的 16 位 PCM。可直接把分轨导入音频工作站，将起点放在 0 秒，再按需混合。

| 文件 | 声部 | 最终混音前的相对增益 |
| --- | --- | --- |
| Music.wav | 铜钟、拨弦、箫、低音与鼓 | +0.372 dB |
| Wind.wav | 天空、远风和空气声 | −1.850 dB |
| Foley.wav | 湿石脚步、护甲与布料 | +0.819 dB |
| Guardian.wav | 低频龙吟、出云与掠风 | −0.717 dB |
| Overtone.wav | 啸声上层泛音 | 0 dB |
| Cloudsong.wav | 《风过云阙》总混，已含动态控制 | 单独使用 |

总混还有自动电平、低频声像调整与限幅。请勿把总混与分轨同时叠放。若需重新合成，可在装有 NumPy 和 SciPy 的普通 Python 环境中执行 python3 src/score.py。它会调用 gullet.py，结果写入 Build/Score。再次运行会覆写该目录中的生成结果。原始 score 文件夹保持不变。

## 可选的底层烘焙工具

Bakers 中包含用于云海、月前薄云、地砖、龙皮、编织纹、头骨与下颌的 C++ 程序及提取脚本。已附上最终烘焙数据，通常无需重新计算。

在装有 g++、OpenMP 与 ImageMagick 的 Linux 环境中运行 python3 Bakers/bake.py compile 可试编译全部程序。使用 python3 Bakers/bake.py sky --full --jobs 4 可重算高分辨率天空。各批次在 Build/Bakes 下使用独立目录。检查结果后再将其中 assets 所需文件复制到制作副本。

可选项包括 sky、clouds、mist、stone、skin、weave、sculpt。sculpt 还需要 NumPy 和 scikit-image。省略 --full 时，天空、云海、近雾和地砖按预览尺寸烘焙。不同编译器、采样数、浮点精度和压缩质量会影响结果。Bakers 适合继续开发，不承诺逐像素复现已交付的纹理。近云的 .dat 与 .png 需成组更新。

外部表面图和月面来源请见 credits.txt。
