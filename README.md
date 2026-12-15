# ChatGPT Musume

Windows x64 桌宠，使用 C++20、Qt Quick 和透明 PNG。平板默认显示 Codex 用量，双击角色切换日期，再次双击返回。立绘来自 DSH-DaFeiYu-Desktop-Pet / Andromedahk，fork 自 VK-1，经 TsukiKenga 项目取得。[素材来源和许可](THIRD_PARTY_NOTICES.md)

## 启动与托盘

解压完整的 Windows x64 便携包，启动 `Musume/Musume.exe`。保留同目录运行库和子目录，运行桌宠无需安装 Qt、Python 或编译器。读取额度需要已登录的 Codex CLI。

- 左键拖动，右键打开自绘菜单。可以刷新额度、切换平板日期、演示咖啡掉落、隐藏或退出。手动刷新至少间隔 5 秒。
- 单击 Windows 通知区域中的 Musume 图标切换显示和隐藏，托盘右键打开相同菜单。隐藏后保留监控，选择「退出」才结束程序。若没有可用托盘，隐藏操作会禁用。
- 菜单支持上下方向键和回车。Esc 关闭菜单，桌宠本身有焦点时 Esc 退出。

## 额度和 Credits

启动时及正常情况下每 60 秒，通过本机 [Codex App Server](https://developers.openai.com/codex/app-server/) 读取当前登录账号的套餐、额度、Credits 和可用重置次数。使用本机 Codex 的登录状态，无需另外提供密钥。需要时可用 `MUSUME_CODEX_EXE` 指定可信 codex.exe 的绝对路径。只调用登录状态和额度查询，不启动模型任务、不购买 Credits、不兑换重置券。读取结束后关闭 CLI 子进程。

- 优先使用 codex 桶。套餐显示采用 `plus → Plus`、`prolite → Pro100`、`pro → Pro200` 的标签映射，`promax` 单列为 Pro Max。标签不代表实付账单。
- 平板显示服务端实际返回的窗口及剩余百分比。普通用量可用性以 `ordinaryUsageAllowed` 为先，缺失时按任一窗口耗尽或明确的限额状态判断。耗尽后显示 Credits，余额缺失时显示 `--`。读取失败会标为 OFFLINE 或用金色 `~` 标记上次数据。
- 首次读取和账号变化只建立基线。Credits 增加或同一窗口部分恢复会掉咖啡。已用量下降且重置时间向后推进、已用量归零或重置券增加时显示金色 Reset。仅时间变化不会当作到账。可用券数大于零时保留券数提示。

## 公开预警

数据来自 [Codex Resets](https://codex-resets.com/)，通过[公开状态 API](https://codex-resets.com/api/docs)独立查询，正常间隔 60 秒。请求不包含 Codex 账号或额度信息。点击提醒下方的来源链接可打开原站。

- 闪烁钞票的「预计」倒计时对应公告的预定时间，「观察」倒计时对应预测观察期的截止时间。没有确切时间或预计时间已过时显示 PENDING，等待站点确认。
- 新全站公告会触发一次个人额度复查。个人用量始终以 Codex 实际响应为准。首次启动不重播旧公告。

## 贴边和镜像

首次启动时角色停在主屏工作区右下角。左键拖动后松手，角色中心落在当前屏幕工作区最外侧的四分之一区域时，窗口会吸附到相应边缘。横纵方向独立判断，因此可以停在四个角。拖到中间区域松手可自由放置。工作区会避开任务栏。

贴右边时角色自动朝左，离开右侧吸附区后松手恢复原朝向。切换时用 260 毫秒完成平面翻转，平板文字始终正向。程序使用用户级 `ChatGPT_Musume/Musume.ini` 记录显示器、贴边方向和位置，测试窗口不会覆盖这些设置。

交互规则参考 [YCTS-otree/VK-1 的拖放逻辑](https://github.com/YCTS-otree/VK-1/blob/29cd6679e113d30822c68ecfc5443b78cf395a6c/dsh-plugin/widget.js#L1669-L1688)。

## 构建与运行

需要 Visual Studio 的 MSVC x64 和 CMake 工具、Windows SDK、Qt 6.8 MSVC x64 及其 Quick、Test、Multimedia 模块。默认复用共享 SDK `G:\C++\tools\Qt\6.8.3\msvc2022_64`。

在项目根目录用 PowerShell 执行以下命令。构建会运行自动关闭的窗口测试和静音 WAV 解码测试。

```powershell
.\build.ps1
.\run.cmd
```

如使用其他 Qt 目录，给构建和测试脚本传入 `-QtRoot`，并为启动脚本设置 `MUSUME_QT_ROOT`。开发构建和测试输出都在 `Temp/build`。用 PowerShell 7 运行 `.\package.ps1 -StageOnly` 可在 Temp 下试打包。运行 `.\package.ps1` 生成版本独立的 Release 目录、ZIP 和 SHA-256 校验文件，已有版本不会被覆盖。

运行 `.\run.cmd --demo` 可离线预览 17 秒。显示 DEMO 标记，依次演示额度、Credits、预警倒计时、重置与咖啡掉落。可以拖到另一侧检查翻面。演示不会读取账号、请求预警站或保存位置。

## 内存回归测试

运行 `.\tests\memory.ps1`。脚本启动一个 30 秒后退出的桌宠窗口，约每 0.5 秒采样一次。平均工作集排除启动前 3 秒，峰值工作集使用 Windows 进程计数器，专用字节取采样最大值。任何一项峰值达到 100,000,000 字节时测试失败。原始数据保存在 `Temp/build/memory.csv`，已加载模块记录在 `Temp/build/modules.txt`。

内存脚本对联网桌宠主进程执行 100 MB 检查，PowerShell 7 还会记录短时 CLI 子进程及合计工作集，合计超限时单独警告。工作集相加可能重复计算共享页。桌宠使用 Qt Quick 软件渲染和 Qt 的 PNG 支持。Qt Multimedia 仅链接到独立音频测试程序。构建时的 CTest 使用离线样例，`--live-check` 则用真实账号和预警站做 27 秒验证，退出码 8 表示个人用量不可用，16 表示站点不可用，24 表示两者均不可用。
