# Tailnote Pixel SC

这是 Tailnote ESP 版使用的 24 × 24 点阵字库。每像素 2 位，保留 4 档透明度。首次生成时包含 1,198 个 Unicode 字符。字库名称避开上游保留名称，本文仅用原名称说明来源。

## 来源与许可

- 上游为 [Adobe 思源黑体简体中文粗体 2.004R](https://github.com/adobe-fonts/source-han-sans/releases/tag/2.004R)，原文件名为 `SourceHanSansSC-Bold.otf`。字库基于该版本的本机字体文件，未附原始 OTF。
- Adobe 版权声明和 SIL Open Font License 1.1 全文见 [OFL.txt](OFL.txt)，对应[上游许可](https://github.com/adobe-fonts/source-han-sans/blob/2.004R/LICENSE.txt)。派生点阵字库 `letters.h` 沿用 OFL 1.1。发布字库或包含它的固件时，请在同一发行包内保留该声明和完整许可。字体许可不覆盖应用程序和酒瓶插画。
- 修改包括按应用字符集裁取、调整字重、对齐、量化，以及用开源基础字形和手绘附加符号组合 ę、Ż、ż。没有调用系统后备字体。

1.1.4 增补低电量提示所需字形。使用同一 2.004R 标签下的 [简体中文粗体 OTF](https://github.com/adobe-fonts/source-han-sans/blob/2.004R/OTF/SimplifiedChinese/SourceHanSansSC-Bold.otf)，SHA-256 为 `3baae4d7da5af78133c2db849814e1c0ca962e490f681714922cc499c6aeb355`。逐字复核了原有 1,530 个点阵，像素均与原版一致。

## 编译和重建

日常编译直接使用 `letters.h`。无需在开发机或设备上安装字体，也无需浏览器。若改变酒单或界面中的文字，在本目录执行以下步骤。

1. 酒单有变动时，用 Node.js 运行 `node data.cjs`，从 `database.json` 更新 `db.h`。
2. 准备 Python 3 和 Pillow。当前生成环境使用 Pillow 13.0.0。运行 `python make_glyphs.py /path/to/SourceHanSansSC-Bold.otf`。脚本校验字体 SHA-256，遇到版本不符、缺字或字形越界时会停止。
3. 重新编译应用。若分发独立固件，请同时附上 `OFL.txt` 和本说明。

完整 ESP 工程仍需放在配套 Mosaico Vibe 的 projects/tailnote 目录内编译。
