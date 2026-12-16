# 第三方素材与组件

## GPT 龙娘

- 立绘来自 [DSH-DaFeiYu-Desktop-Pet / Andromedahk](https://github.com/Andromedahk/DSH-DaFeiYu-Desktop-Pet)，fork 自 [VK-1 / VKmich16](https://github.com/VKmich16/VK-1)。[设计者主页](https://space.bilibili.com/4168597)。
- 本项目从 [TsukiKenga/dsh-balance-pet-extend](https://github.com/TsukiKenga/dsh-balance-pet-extend/tree/18eee6a9762656a281ac44b90991c4228f531b32) 取得原图，平板三角点参考同一提交的 `lib/index.js` 中的 `TABLET_TRIO`。
- 上游文件为 `assets/sprites/gpt.png`，项目内保存为 `assets/gpt.png`，尺寸 1536 × 1024，未改动图片内容。SHA-256 为 `41f79346666fbb776ee2baef2a0cf044850a50e30c177b3adf9bb14e84296467`。
- [上游第三方说明](https://github.com/TsukiKenga/dsh-balance-pet-extend/blob/18eee6a9762656a281ac44b90991c4228f531b32/THIRD-PARTY-NOTICES.txt) 单列了立绘的来源和署名要求。分发时请保留以上署名以及 [TsukiKenga](licenses/TsukiKenga-LICENSE.txt) 和 [VKmich16](licenses/VK-1-LICENSE.txt) 的许可声明。两份代码许可不单独决定这张立绘的授权范围。

## 表情、摸头和音效

交互规则、坐标与素材取自 [YCTS-otree/VK-1 的 dsh-plugin](https://github.com/YCTS-otree/VK-1/tree/29cd6679e113d30822c68ecfc5443b78cf395a6c/dsh-plugin)，原始出处见该提交的 [asset-sources.json](https://github.com/YCTS-otree/VK-1/blob/29cd6679e113d30822c68ecfc5443b78cf395a6c/dsh-plugin/asset-sources.json) 和 [VK-1 许可](licenses/VK-1-LICENSE.txt)。

- 三张 `face-gpt-*.png` 表情差分来自 `dsh-balance-pet-macos/Resources`。
- 五张 `pat_hand_*.png`、受击声 `hit.mp3` 和补给声 `feed.mp3` 来自「大肥鱼桌宠现代化改_D-16BVM（2026）」。仓库保留原文件，便携版使用从原 MP3 解码的 PCM。

## Qt

Windows 便携包动态链接 Qt 6.8.3，包含 Qt Project 的运行库和插件。Qt 源码见 [Qt 6.8.3 源码归档](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/)，许可文本见 [LGPL 3.0](licenses/LGPL-3.0-only.txt) 和 [GPL 3.0](licenses/GPL-3.0-only.txt)。可替换包内兼容的 Qt 动态库。便携包还包含 Microsoft Visual C++ x64 运行库。

## 预警数据

公开预警由 [Codex Resets](https://codex-resets.com/) 提供。预告不保证个人额度已恢复。

## 咖啡素材

`assets/coffee.png` 由内置 image_gen 工具生成，使用原始透明 PNG。生成提示词如下。

> Create a single original collectible item sprite: one cute porcelain coffee cup full of warm cappuccino with a white foam heart, handle on right, no saucer. Match the desktop illustration's Japanese anime look: delicate dark violet contour, luminous soft white ceramic shaded pale lavender, pastel lilac band and a tiny gold four-point star, soft cel-shaded highlights, rich brown crema. Slight overhead three-quarter view so coffee is obvious. Designed to read at 64px, crisp silhouette, centered, fills 90% of a square canvas. Fully transparent background, no shadow on ground, no text, no people, no other objects or particles.
