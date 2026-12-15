# ChatGPT Musume

Windows x64 桌面原型（M0），使用 C++20、Qt Quick 和透明 PNG。平板显示本机时间，双击角色切换日期，左键拖动，右键或 Esc 退出。立绘来自 DSH-DaFeiYu-Desktop-Pet / Andromedahk，fork 自 VK-1，经 TsukiKenga 项目取得。[素材来源和许可](THIRD_PARTY_NOTICES.md)

## 贴边和镜像

首次启动时角色停在主屏工作区右下角。左键拖动后松手，角色中心落在当前屏幕工作区最外侧的四分之一区域时，窗口会吸附到相应边缘。横纵方向独立判断，因此可以停在四个角。拖到中间区域松手可自由放置。工作区会避开任务栏。

贴右边时角色自动朝左，离开右侧吸附区后松手恢复原朝向。平板文字始终正向，透明区域随立绘翻转。程序使用用户级 `ChatGPT_Musume/Musume.ini` 记录显示器、贴边方向和位置，测试窗口不会覆盖这些设置。

交互规则参考 [YCTS-otree/VK-1 的拖放逻辑](https://github.com/YCTS-otree/VK-1/blob/29cd6679e113d30822c68ecfc5443b78cf395a6c/dsh-plugin/widget.js#L1669-L1688)。

## 构建与运行

需要 Visual Studio 的 MSVC x64 和 CMake 工具、Windows SDK、Qt 6.8 MSVC x64 及其 Quick、Test、Multimedia 模块。默认复用共享 SDK `G:\C++\tools\Qt\6.8.3\msvc2022_64`。

在项目根目录用 PowerShell 执行以下命令。构建会运行自动关闭的窗口测试和静音 WAV 解码测试。

```powershell
.\build.ps1
.\run.cmd
```

如使用其他 Qt 目录，给构建和测试脚本传入 `-QtRoot`，并为启动脚本设置 `MUSUME_QT_ROOT`。开发构建和测试输出都在 `Temp/build`。本阶段没有独立发行包。

## 内存回归测试

运行 `.\tests\memory.ps1`。脚本启动一个 30 秒后退出的桌宠窗口，约每 0.5 秒采样一次。平均工作集排除启动前 3 秒，峰值工作集使用 Windows 进程计数器，专用字节取采样最大值。任何一项峰值达到 100,000,000 字节时测试失败。原始数据保存在 `Temp/build/memory.csv`，已加载模块记录在 `Temp/build/modules.txt`。

桌宠使用 Qt Quick 软件渲染和 Qt 的 PNG 支持。Qt Multimedia 仅链接到独立音频测试程序。当前未接入 Codex 账号、额度查询或原生 Pet，后续增加后台进程、音效、动画和更多角色时需重新测量总开销。
