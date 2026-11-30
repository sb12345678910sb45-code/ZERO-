# ZERO 综合开发工具箱 2.0.0

Qt 6.9.3 Widgets、C++20、CMake，Android 9+ / arm64-v8a。

## 当前已接入的操作

- 工作台模块卡片可点击导航。
- Android 页面：读取应用可访问的设备、存储和网络信息；导出 TXT 诊断报告；选择 APK 做哈希和 ASCII 字符串静态检查。
- 逆向/病毒分析页面：文件 SHA-256、基础元数据、ASCII 字符串提取，可导出报告。不会执行样本或声称已完成病毒判定。
- 游戏实验室：离线 DPI/灵敏度换算，并保存上次结果。
- Windows C++ 页面：生成 C++20 main.cpp 和 CMakeLists.txt 工程模板。
- Shell 页面：生成只读 Android 诊断命令并复制；应用本身不拥有通用 ADB Shell 权限。
- AI 页面：用户自行配置 OpenAI-compatible Chat Completions API 地址、Key 和模型，保存设置并发送请求。
- 网页页面：HTML 编辑、预览、保存。
- Mod 页面：生成 mod.json 元数据。
- 设置页面：查看版本信息、清除本机保存的 AI 配置。

## 尚未接入

ADB 无线配对/命令执行、系统级 Logcat、APK 安装/卸载、Windows 原生编译运行、真实游戏进程适配、完整 PE/反汇编分析、YARA 引擎、Mod 安装器和完整 AI 项目自动构建流程尚未实现。页面不会把这些规划项伪装成已完成能力。

## 构建

GitHub Actions 工作流：`.github/workflows/android-apk.yml`。工作流构建 ARM64 APK，执行签名并验证包名、最低 SDK 和 ARM64 原生库。最终是否构建成功以对应 Actions run 为准。
