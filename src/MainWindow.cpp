#include "MainWindow.h"
#include "ModulePage.h"

#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("ZERO 综合开发工具箱");
    resize(460, 850);
    setStyleSheet("QMainWindow{background:#0d1520;} QWidget{color:#e8eff8;} QComboBox{background:#192738;border:1px solid #34485f;border-radius:8px;padding:9px;color:#f1f5fb;}");

    auto *root = new QWidget(this);
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *top = new QWidget(root);
    top->setStyleSheet("background:#111d2b;border-bottom:1px solid #29394d;");
    auto *topLayout = new QVBoxLayout(top);
    topLayout->setContentsMargins(16, 12, 16, 12);
    heading_ = new QLabel("ZERO · 综合开发工具箱", top);
    heading_->setStyleSheet("font-size:20px;font-weight:700;color:#f3f7fc;");
    topLayout->addWidget(heading_);
    navigation_ = new QComboBox(top);
    navigation_->addItems({"工作台","模块目录","游戏辅助实验室","逆向分析中心","Windows C++","Android / ADB","Shell 实验室","病毒分析实验室","AI 编程中心","Mod 管理中心","网页开发中心","设置"});
    topLayout->addWidget(navigation_);
    layout->addWidget(top);

    stack_ = new QStackedWidget(root);
    layout->addWidget(stack_, 1);
    setCentralWidget(root);

    stack_->addWidget(makeDashboard());
    pageIndex_["工作台"] = 0;
    addPage("模块目录","模块目录","ZERO 当前可用工具入口。",{"ADB 配对、设备枚举与只读诊断","APK 权限查看、安装与卸载确认","PE 静态解析与入口点反汇编","官方 YARA 4.5.5（Android）/ 规则子集（Windows）","AI API、网页、Mod 与 C++ 工作区"});
    addPage("游戏辅助实验室","游戏辅助实验室","离线灵敏度工具和用户授权的独立系统浮窗。",{"eDPI / DPI 灵敏度换算","Android 系统悬浮窗（需特殊权限）","不读取或修改游戏进程","不提供注入或反作弊绕过"});
    addPage("逆向分析中心","逆向分析中心","对用户有权分析的文件执行静态解析与入口点反汇编。",{"SHA-256 与文件元数据","PE DOS / COFF / Optional Header","PE 节表与导入 DLL","Capstone x86 / x64 / ARM / ARM64 入口点反汇编","ASCII 字符串提取"});
    addPage("Windows C++","Windows C++ 开发中心","生成 C++20 工程，并在 Windows 主机调用本机 CMake。",{"生成 CMakeLists.txt 与 main.cpp","配置 CMake 工程","Release 编译","运行生成的 EXE","编译器输出与错误日志"});
    addPage("Android / ADB","Android / ADB 中心","通过可信局域网中的外部 ADB Server 管理授权设备。",{"ADB 设备枚举","Wireless Debugging host:pair / host:connect","只读 Shell 命令","最近 300 行 Logcat","APK 包名与声明权限解析","系统确认式 APK 安装 / 卸载","设备、存储、网络诊断与报告"});
    addPage("Shell 实验室","Shell 实验室","通过外部 ADB Server 执行白名单中的只读设备诊断命令。",{"getprop / id / uname / df","dumpsys battery / window","pm list packages","logcat -d -t 300","命令白名单限制，不执行任意 Shell"});
    addPage("病毒分析实验室","病毒分析实验室","仅对样本执行静态检查和受限规则匹配，不执行样本。",{"SHA-256 与文件元数据","PE 头、节表、导入 DLL 静态解析","Capstone 入口点反汇编","YARA 官方引擎 / 规则子集扫描","不等同于完整官方 YARA 引擎"});
    addPage("AI 编程中心","AI 编程中心","使用用户自己的 OpenAI-compatible Chat Completions 服务。",{"日常模式","ADB 模式","代码模式","网页构建模式","软件构建模式","API Key 仅保留在当前运行内存"});
    addPage("Mod 管理中心","Mod 管理中心","创建 Mod 元数据并对用户选择的文件执行可恢复操作。",{"生成与校验 JSON manifest","单个 Mod 文件复制安装","覆盖前备份原文件","卸载时移动到备份文件","不自动猜测游戏目录或解压任意 Mod 包"});
    addPage("网页开发中心","网页开发中心","HTML 文件编辑、保存与本地预览。",{"打开 HTML 文件","编辑并保存 HTML","刷新 QTextBrowser 预览","预览不执行 JavaScript"});
    addPage("设置","设置","ZERO 应用信息与运行环境说明。",{"应用版本：2.0.0","目标架构：Android arm64-v8a","Windows x64 独立构建","AI API Key 不持久化"});

    connect(navigation_, &QComboBox::currentTextChanged, this, [this](const QString &key) {
        const int index = pageIndex_.value(key, 0);
        stack_->setCurrentIndex(index);
        heading_->setText("ZERO · " + key);
    });
}

void MainWindow::addPage(const QString &key, const QString &title,
                         const QString &description, const QStringList &items)
{
    pageIndex_[key] = stack_->addWidget(new ModulePage(title, description, items, stack_));
}

QWidget *MainWindow::makeDashboard()
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 18, 16, 20);
    layout->setSpacing(16);

    auto *hero = new QLabel("欢迎使用 ZERO\n综合开发工具箱  ·  2.0.0\n游戏系统研究 · 逆向分析 · 多平台开发 · AI 编程");
    hero->setWordWrap(true);
    hero->setStyleSheet("background:#192f49;border:1px solid #315174;border-radius:14px;padding:22px;font-size:17px;font-weight:600;color:#f3f7fc;");
    layout->addWidget(hero);

    auto *section = new QLabel("核心工作区");
    section->setStyleSheet("font-size:18px;font-weight:700;");
    layout->addWidget(section);

    auto *gridHost = new QWidget(page);
    auto *grid = new QGridLayout(gridHost);
    grid->setContentsMargins(0,0,0,0);
    grid->setSpacing(10);
    const QList<QPair<QString,QString>> cards = {
        {"游戏辅助实验室","离线算法 · Overlay"},
        {"逆向分析中心","PE · DLL · 汇编"},
        {"Windows C++","C++20 · CMake"},
        {"Android / ADB","设备诊断 · APK"},
        {"Shell 实验室","只读诊断 · 清理预览"},
        {"病毒分析实验室","静态分析 · YARA"},
        {"AI 编程中心","代码 · 调试 · 构建"},
        {"Mod 管理中心","项目 · 配置 · 版本"}
    };
    for (int i=0; i<cards.size(); ++i) {
        auto *tile = new QPushButton(cards[i].first + "\n" + cards[i].second, gridHost);
        tile->setCursor(Qt::PointingHandCursor);
        tile->setMinimumHeight(82);
        tile->setStyleSheet("QPushButton{text-align:left;background:#172536;border:1px solid #2b4058;border-radius:10px;padding:12px;font-weight:600;color:#e7eff9;} QPushButton:pressed{background:#24466a;}");
        const QString target = cards[i].first;
        connect(tile, &QPushButton::clicked, this, [this, target] { navigation_->setCurrentText(target); });
        grid->addWidget(tile, i/2, i%2);
    }
    layout->addWidget(gridHost);

    auto *note = new QLabel("点击下方模块卡片可直接进入工具；具体可用功能以各模块页面的实际操作为准。", page);
    note->setWordWrap(true);
    note->setStyleSheet("color:#91a3b9;font-size:12px;");
    layout->addWidget(note);
    layout->addStretch();
    scroll->setWidget(page);
    return scroll;
}
