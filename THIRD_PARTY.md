# 第三方组件

- Qt 6：Widgets、Gui、Core、Sql、Concurrent，使用动态链接。Qt 开源版本按 LGPL-3.0 或 GPL 条款提供；发布方也可使用 Qt 商业许可证。发布时须随所用 Qt 版本提供对应许可证、版权声明以及满足 LGPL 要求的替换和源码获取说明。
- SQLite：通过 Qt SQL 的 QSQLITE 插件使用，SQLite 本身为公有领域；Qt 驱动遵循所用 Qt 版本的许可。
- NSIS：安装器工具，采用 zlib/libpng 许可证及其随附组件条款。

节点布局使用本项目的径向树实现；没有复制第三方布局代码。

## v0.1.0 发行包中的 Qt

- Qt 版本：6.8.3（MSVC x64），DLL 动态链接。Qt 版权及各组件作者声明见 [Qt 6.8.3 官方源码和许可证](https://download.qt.io/archive/qt/6.8/6.8.3/single/) 与 [Qt 6.8 许可说明](https://doc.qt.io/qt-6.8/licensing.html)。
- 对应源码：[Qt 6.8.3 完整源码包（tar.xz）](https://download.qt.io/archive/qt/6.8/6.8.3/single/qt-everywhere-src-6.8.3.tar.xz)。Qt 库源码和各组件的 LICENSES、版权及第三方声明均可从该版本源码包获得。
- Qt 本身的 [LGPL-3.0](Qt-LGPL-3.0.txt) 和 [GPL-3.0](Qt-GPL-3.0.txt) 文本随本次发布提供。
- 安装目录 %LOCALAPPDATA%/DesktopFlow 内的 Qt DLL 与插件为独立动态库。退出程序后，可备份并使用 ABI 兼容的修改版库替换它们；不限制为调试修改版 Qt 所必需的逆向工程。
- SQLite 版权与许可：[SQLite 公有领域声明](https://www.sqlite.org/copyright.html)。NSIS：[许可](https://nsis.sourceforge.io/License)。Microsoft VC++ 运行时与 Direct3D 编译器遵循 Microsoft 的再分发许可。

以上第三方许可与 DesktopFlow 自身源码的许可是两回事。
