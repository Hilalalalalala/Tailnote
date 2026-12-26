# 尾调 · Tailnote

像素风的随身酒馆。阿墨在吧台等你，翻翻酒单、查看酒柜，或者玩一轮猜杯中物。

| 目录 | 版本 | 运行方式 |
| --- | --- | --- |
| [esp](esp/) | Mosaico · ESP32-S31 | 把该目录的内容放到配套 ESP-Mosaico Vibe 工作区的 `projects/tailnote/`，使用该工作区的构建工具。 |
| [miniprogram](miniprogram/) | 微信小程序 | 使用微信开发者工具导入包含 `project.config.json` 的外层目录。配置默认使用游客 AppID。 |

两个版本独立保存数据。此仓库不含网页版、用户手记、设备分区备份、本机开发环境或登录凭据。

## 素材说明

插画包含 AI 辅助生成的像素图。酒款名、商标和包装用于辨识酒款，项目与相关品牌无合作或背书关系。此处未授予第三方标识、包装或插画的再许可。

ESP 使用 Tailnote Pixel SC 点阵字库。字库来源和修改见 [字体说明](esp/components/app_hello/FONT.md)，随附 [SIL OFL 1.1](esp/components/app_hello/OFL.txt)。该许可只适用于字库。
