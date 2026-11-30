# ZERO 综合开发工具箱 2.0.0

Qt 6.9.3 Widgets、C++20、CMake。Android ARM64 APK 和 Windows x64 桌面构建由 GitHub Actions 生成。

## 当前已实现

- Android/ADB 页面：连接局域网中已启动并允许远程访问的 ADB Server（TCP 5037），枚举设备，执行受限只读 Shell 命令，读取最近 300 行 Logcat。
- 设备诊断：显示应用可访问的系统、存储和网络信息并导出 TXT。
- 文件静态分析：SHA-256、基础 PE/DOS 头字段检查；不执行样本。
- Windows x64：CI 编译桌面程序、部署 Qt 运行库并执行启动冒烟测试。
- APK：Android ARM64 打包、签名验证、包名/SDK/ABI 检查。

## 明确未实现

- ADB 无线配对协议向导；当前需要外部电脑 ADB Server 已启动并在可信局域网开放 TCP 5037。不要把 ADB Server 暴露到公网。
- APK 安装/卸载和 AndroidManifest 二进制权限解析。
- 完整 PE 节表/导入表解析、反汇编/反编译器、YARA 官方引擎。
- 游戏真实进程适配、游戏 Overlay。
- Mod 文件安装/卸载管理器。
- Windows 页面内的编译器配置与一键运行工作区（当前由 CI 构建 Windows 程序）。
- AI 服务和完整项目自动构建。

不提供入侵、破坏设备或恶意软件部署功能。恶意样本分析仅限防御性静态检查。

## ADB 连接方式

在可信的同一局域网 Windows/Linux/macOS 电脑上启动 ADB Server，并允许 ZERO 连接该电脑的 TCP 5037 端口；在 ZERO 的 Android/ADB 页面填写电脑 IP，刷新设备后选择设备。ADB Server 默认通常只监听本机回环地址，需由设备所有者自行配置局域网访问；使用后应关闭远程监听。

## 构建

- Android ARM64：`.github/workflows/android-apk.yml`
- Windows x64：`.github/workflows/windows-build.yml`

只有对应 Actions 的构建、签名/打包和冒烟测试成功，才视为该平台构建通过。真机安装和真实设备 ADB 连接仍需在目标设备上验收。
