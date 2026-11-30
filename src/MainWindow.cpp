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
    addPage("模块目录","模块目录","ZERO 功能模块总览。",{"游戏辅助与离线实验","逆向分析与样本研究","Windows C++ 开发","Android / ADB 设备诊断","Shell 只读实验室","病毒静态分析","AI 编程中心","Mod 与网页开发"});
    addPage("游戏辅助实验室","游戏辅助实验室","管理自有项目、离线算法实验和可视化组件。",{"Trainer：离线单机数值实验","ESP：自有测试程序对象可视化","瞄准算法离线评估","Overlay 独立窗口原型","项目配置、日志与版本记录"});
    addPage("逆向分析中心","逆向分析中心","围绕获授权样本开展静态分析与构建版本研究。",{"PE / DLL 元数据与导入表","字符串与交叉引用记录","反汇编与反编译工作记录","二进制差异与版本标识","分析结论、证据与复现步骤"});
    addPage("Windows C++","Windows C++ 开发中心","C++20、MSVC x64 与 Windows API 工程入口。",{"CMake 工程模板","进程、线程与 IPC 实验","DLL 工程模板","自有测试程序 Hook 原理验证","日志、崩溃诊断与自动化测试"});
    addPage("Android / ADB","Android / ADB 中心","设备连接、诊断与应用开发工具入口。",{"ADB 设备枚举与连接状态","设备属性与系统信息查询","Logcat 日志查看","APK 元数据检查","应用安装与卸载管理","授权目录文件传输"});
    addPage("Shell 实验室","Shell 实验室","设备 Shell 诊断、脚本管理和受限清理工作流。",{"ADB Shell 只读诊断命令","Fastboot 设备与分区信息查询","设备分区布局查看","Shell 脚本静态检查","限定缓存目录清理预览","破坏性行为离线模拟"});
    addPage("病毒分析实验室","病毒分析实验室","恶意代码样本的静态分析、检测与隔离研究入口。",{"样本元数据与 SHA-256 清单","恶意代码静态分析记录","行为模拟与事件时间线","隔离沙箱实验记录","YARA 规则管理与匹配结果","检测与清除方案记录"});
    addPage("AI 编程中心","AI 编程中心","集中管理代码解释、补丁生成、调试和项目构建任务。",{"C++ 编程模式","逆向分析辅助模式","ADB / Android 模式","网页构建模式","软件构建模式","错误日志分析与修复记录"});
    addPage("Mod 管理中心","Mod 管理中心","管理 Mod 项目、版本、配置和安装包元数据。",{"Mod 项目清单","配置文件查看","版本与依赖记录","安装包元数据"});
    addPage("网页开发中心","网页开发中心","网页项目结构、预览和前端调试工作区。",{"HTML / CSS / JavaScript 项目","页面结构检查","资源清单与构建记录"});
    addPage("设置","设置","ZERO 应用信息与运行设置。",{"应用版本：1.0.0","目标架构：Android arm64-v8a","界面主题：深色","设备执行与 AI 服务尚未接入"});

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
