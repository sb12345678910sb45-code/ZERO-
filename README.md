# ZERO 综合开发工具箱 2.0.0

Qt 6.9.3、C++20、CMake。Android ARM64 APK 与 Windows x64 桌面程序由 GitHub Actions 构建。

## 已实现功能

- **Android / ADB**：连接可信局域网中的外部电脑 ADB Server；设备枚举；通过 `host:pair` / `host:connect` 执行无线调试配对；只读 Shell 白名单；最近 300 行 Logcat。
- **APK 管理**：Android PackageManager 解析 APK 包名、版本和声明权限；PackageInstaller 安装会话交给系统确认；卸载通过系统确认界面。需要用户允许安装未知应用。
- **设备诊断**：系统、存储、网络信息和 TXT 报告导出。
- **PE 静态分析**：SHA-256、DOS/COFF/Optional Header、架构、入口 RVA、节表、导入 DLL、ASCII 字符串。
- **反汇编**：集成 Capstone 5.0.6，支持 x86、x64、ARM、ARM64 的 PE 入口点指令解码。
- **YARA**：Android ARM64 APK 集成 VirusTotal YARA 4.5.5 官方引擎；Windows 构建暂时使用明确受限的兼容规则子集。
- **AI**：OpenAI-compatible Chat Completions API 请求，日常、ADB、代码、网页、软件模式。API Key 只在当前进程内存中使用。
- **网页**：HTML 打开、编辑、保存和 QTextBrowser 预览；预览不执行 JavaScript。
- **Mod**：JSON manifest 生成/校验；单文件复制安装、覆盖前备份、卸载时移入备份。
- **Windows C++**：生成 C++20/CMake 工程；Windows 版可调用本机 CMake 配置、编译 Release 并运行 EXE。
- **游戏实验室**：离线 eDPI 换算；Android 用户授权后显示独立系统悬浮窗，不注入游戏进程。

## 已知限制

- Windows x64 当前使用受限 YARA 规则子集；完整官方 YARA 4.5.5 集成在 Android ARM64 APK 中。
- PE 解析尚未覆盖所有导入函数、导出、资源目录、异常目录和反编译；Capstone 当前解码入口点附近的有限字节，不是完整交互式反汇编工作台。
- 游戏 Overlay 只是独立系统浮窗，不读取、修改或注入游戏进程，不绕过反作弊。
- Mod 管理目前按用户选择的单个文件复制/备份，不自动解压任意压缩包或猜测游戏目录。
- AI 是 API 对话请求，不会自动生成并构建完整多文件工程。
- ADB 需要外部电脑 ADB Server，且配对端口、连接端口不同。TCP 5037 仅在可信局域网开放，禁止暴露公网。
- Android APK 安装/卸载都需要系统用户确认；Windows EXE 只能在 Windows 主机运行。

不提供病毒入侵、设备破坏、黑屏/毁机或未经授权的进程篡改能力。

## 构建

- Android ARM64：`.github/workflows/android-apk.yml`
- Windows x64：`.github/workflows/windows-build.yml`

CI 验证 APK 签名、包名、SDK 和 ABI；Windows CI 编译、部署 Qt 运行库并运行自检。CI 当前使用临时调试签名密钥，不是正式发布密钥；不同 CI 构建之间可能无法覆盖安装，升级测试版前可能需要卸载旧版。正式发布应配置持久化私有签名密钥。
