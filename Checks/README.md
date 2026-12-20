# 下载与校验

[返回项目首页](../README.md) · [全部发布记录](https://github.com/Kaelisth/YunQue/releases) · [原始文件校验值](SHA256SUMS.txt)

下列链接指向每个版本的原始附件。GitHub 自动生成的 Source code 压缩包只包含相应提交中的文件，不包含独立的发布附件。

| 版本 | 内容 | 下载原件 | 大小 |
| --- | --- | --- | ---: |
| [v2.0.1](https://github.com/Kaelisth/YunQue/releases/tag/v2.0.1) | 自由探索修订版 | [YunQue_Explore_UE59_2.0.1.zip](https://github.com/Kaelisth/YunQue/releases/download/v2.0.1/YunQue_Explore_UE59_2.0.1.zip) | 334.92 MiB |
| [v2.0.1](https://github.com/Kaelisth/YunQue/releases/tag/v2.0.1) | Windows 安装与游玩手册 | [YunQue_UE59_Windows_Guide_2.0.1.pdf](https://github.com/Kaelisth/YunQue/releases/download/v2.0.1/YunQue_UE59_Windows_Guide_2.0.1.pdf) | 2.75 MiB |
| [v2.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v2.0.0) | 自由探索初版 | [YunQue_Explore_UE59.zip](https://github.com/Kaelisth/YunQue/releases/download/v2.0.0/YunQue_Explore_UE59.zip) | 334.90 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | Blender 工程 | [YunQue.blend](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue.blend) | 236.73 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | Blender 制作源包 | [YunQue_Workshop.zip](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_Workshop.zip) | 210.76 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | UE 镜头工程 | [YunQue_UE59.zip](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_UE59.zip) | 474.49 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | 镜头与场景手册 | [YunQue_Guide.pdf](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_Guide.pdf) | 8.76 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | 天廊 · 4K | [YunQue_01_Causeway_4K.png](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_01_Causeway_4K.png) | 36.19 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | 回望 · 4K | [YunQue_02_Pilgrim_4K.png](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_02_Pilgrim_4K.png) | 31.76 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | 破云 · 4K | [YunQue_03_Chizun_4K.png](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_03_Chizun_4K.png) | 37.82 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | 1080p 片段 | [YunQue_FirstLook_1080p.mp4](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_FirstLook_1080p.mp4) | 7.60 MiB |
| [v1.0.0](https://github.com/Kaelisth/YunQue/releases/tag/v1.0.0) | 封面图 | [YunQue_Preview.jpg](https://github.com/Kaelisth/YunQue/releases/download/v1.0.0/YunQue_Preview.jpg) | 0.43 MiB |

## 下载后怎么核对

在 Windows 文件资源管理器中打开下载目录，在地址栏输入 `cmd` 并按回车。运行以下命令，其他文件替换双引号里的文件名即可。

```bat
certutil -hashfile "YunQue_Explore_UE59_2.0.1.zip" SHA256
```

在 [SHA256SUMS.txt](SHA256SUMS.txt) 中找到同名文件，逐位比较 64 个字符。若不一致，请先核对版本并重新下载原件。每个发布页也附有一个只包含该版本文件的校验清单。

Linux 用户可把某个版本的全部附件放进同一个空目录，在该目录执行 `sha256sum -c SHA256SUMS.txt`。请使用该版本随附的清单。
