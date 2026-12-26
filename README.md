# DesktopFlow

Windows 桌面上的月历、任务清单、随记与思维导图。应用嵌入桌面，数据保存在本机。

**[下载 Windows 安装包（EXE）](https://github.com/LeeVinci-HUST/DesktopFlow/releases/latest/download/DesktopFlow-Setup.exe)** · [查看版本记录](https://github.com/LeeVinci-HUST/DesktopFlow/releases)

## 下载与安装

在本仓库的 **Releases** 中打开最新版本，下载 **DesktopFlow-Setup.exe**。双击安装，完成后可从桌面快捷方式启动。支持 Windows 10 / 11 x64，安装包包含 Qt、SQLite 驱动和 MSVC 运行库。安装到当前用户目录，无需配置开发环境。

安装或升级前，先在系统托盘退出正在运行的 DesktopFlow。安装包未签名。可用 PowerShell 的 Get-FileHash 核对发布页上的 SHA-256。

## 使用

- 月历选择日期，点击右上角 + 新建任务。时间可留空，开启跨天后设置结束日期，起止两天都计入。月历每天最多显示两行，其余显示为 +N。
- 在任务清单点圆圈完成任务，右键编辑或删除。跨天任务共享完成状态，在全部日期中只出现一次。
- 随记支持普通文字和待办混排。点击待办切换当前行，回车继续，空行回车结束。内容自动保存。
- 思维导图独立于任务。在空白处右键新建独立主题，选择节点添加分支，双击编辑。拖动空白处平移，滚轮缩放，按 Esc 关闭。清空前会要求确认。
- 默认常驻。点击右箭头收起，移到屏幕右侧临时展开，点击圆点恢复常驻。省略号菜单可设置显示器、自动收起延时和开机启动。

## 数据和隐私

任务与导图保存在 %APPDATA%\DesktopFlow\desktopflow.sqlite，随记保存在同目录的 notes.txt。备份时先退出程序，再复制该目录。卸载保留个人数据。log 目录可能包含诊断信息及崩溃转储，请勿直接公开。

玻璃效果使用本机 Windows 壁纸缓存模拟。程序依赖 Explorer 的桌面窗口结构，隐藏桌面图标时可能无法挂载。全屏应用会遮挡挂件。多屏、混合缩放或动态壁纸下背景可能与桌面有差异。

## 从源码构建

使用 Visual Studio 2026 的 C++ 桌面开发工具、Windows SDK、CMake 4.2 或更新版本，以及 Qt 6.8.3 MSVC x64（Widgets、Sql、Concurrent）。以下命令在项目根目录的开发者 PowerShell 执行，请按实际路径修改。

~~~powershell
$qt = 'C:\Qt\6.8.3\msvc2022_64'
cmake -S . -B build-vs2026 -G "Visual Studio 18 2026" -A x64 -T host=x64 "-DCMAKE_PREFIX_PATH=$qt"
cmake --build build-vs2026 --config Release --parallel
& "$qt\bin\windeployqt.exe" --release --no-translations .\build-vs2026\Release\DesktopFlow.exe
~~~

如将 Qt 放在 tools/Qt，也可使用 cmake --preset vs2026 和 cmake --build --preset release。

## 制作安装包

安装 NSIS 3 后，在开发者 PowerShell 运行以下命令。打包脚本会收录 dist 下全部文件，请使用干净的构建目录，并在发布前确认运行库和第三方许可文件齐全。

~~~powershell
.\installer\package.ps1 -BuildDirectory .\build-vs2026 -QtBin "$qt\bin" -Makensis 'C:\Program Files (x86)\NSIS\makensis.exe'
~~~

生成文件位于 installer/DesktopFlow-Setup.exe。依赖说明见 [THIRD_PARTY.md](THIRD_PARTY.md)。
