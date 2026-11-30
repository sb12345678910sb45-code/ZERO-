# ZERO 综合开发工具箱 2.0.0

Qt 6.9.3 Widgets、C++20、CMake。Android ARM64 APK 与 Windows x64 桌面程序由 GitHub Actions 构建。

## 已接入的真实功能

### Android / ADB
- 连接可信局域网内的电脑 ADB Server（TCP 5037），枚举设备。
- 通过 ADB Server 的 `host:pair` / `host:connect` 执行 Android 无线调试配对和 TLS 连接。需要分别输入设备的配对 IP/端口、连接端口和六位配对码；电脑 ADB Server 必须支持无线配对。
- 执行命令白名单中的只读 Shell 诊断命令；读取最近 300 行 Logcat。
- 选择 APK，读取包名、版本和声明权限；使用 Android PackageInstaller 创建安装会话并交由系统确认；卸载通过系统 ACTION_DELETE 确认。
- 设备、存储、网络诊断和 TXT 报告导出。

### 静态分析
- SHA-256、PE DOS/COFF/Optional Header、架构、入口 RVA、节表、导入 DLL 和 ASCII 字符串检查。
- YARA 规则子集扫描：ASCII 字符串、nocase、any/all of them、简单的字符串 ID and/or 条件。
- 不加载或执行样本；规则子集不等同于 VirusTotal 官方完整 YARA 引擎。

### 其他工作区
- AI：OpenAI-compatible Chat Completions 请求，支持日常、ADB、代码、网页、软件模式。API Key 只在当前运行时内存中使用，不写入设置。
- 网页：HTML 打开、编辑、保存和 QTextBrowser 预览；预览不执行 JavaScript。
- Mod：生成和校验 JSON manifest；单个 Mod 文件安装前备份旧文件，卸载时移动到可恢复备份。不是 ZIP/多文件插件安装器。
- Windows C++：生成 C++20/CMake 项目；Windows 版可调用本机 CMake 配置、编译和运行 EXE。Android 版不能执行 Windows EXE。
- 游戏实验室：离线 eDPI 灵敏度换算；Android 系统悬浮窗需要用户授予“显示在其他应用上层”权限。悬浮窗不注入或修改游戏进程。

## 明确的边界 / 尚未完成

- 尚未集成完整官方 YARA 库；当前是明确受限的规则子集。
- 尚未实现完整 PE 导入函数/导出/资源解析、反编译器和完整多架构反汇编工作台。
- 尚未实现游戏进程读取、修改、注入或反作弊绕过；Overlay 仅为用户授权的独立系统浮窗。
- Mod 目前按用户选择的单个文件复制/备份，不自动解压任意 Mod 包或猜测游戏目录。
- AI 目前是 API 请求界面，不会自动生成、写入并构建整套多文件工程。
- ADB 需要外部电脑 ADB Server；ZERO 不会在 Android 沙盒中伪造本机 ADB 权限。只在可信局域网开放 TCP 5037，禁止暴露公网。
- APK 安装需要用户允许 ZERO 安装未知应用，并由系统确认；卸载也需要系统确认。
- Windows EXE 只能在 Windows 环境运行。Android 端只生成 Windows 工程文件。

不提供病毒入侵、设备破坏、黑屏/毁机或未经授权的进程篡改功能。

## 构建与签名

- Android ARM64：`.github/workflows/android-apk.yml`
- Windows x64：`.github/workflows/windows-build.yml`

CI 会验证 APK 签名、包名、SDK、ABI，并对 Windows 程序执行自检。当前 CI 使用临时调试签名密钥，不是正式发布密钥；不同运行生成的 APK 不能直接覆盖安装彼此。升级测试版前可能需要先卸载旧版。正式发布应配置持久化的私有签名密钥。
