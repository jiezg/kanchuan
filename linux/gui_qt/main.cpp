/* main.cpp - cimbar Qt 应用入口
 * 对应 aardio main.aardio 末尾的 mainForm.show() + win.loopMessage()
 */
#include <QApplication>
#include <QIcon>
#include <QtPlugin>
#include "MainWindow.h"

// 静态 Qt5 构建：必须显式导入平台插件
// QXcbIntegrationPlugin: X11 环境（目标麒麟机器部署 + X server 测试）
// QOffscreenIntegrationPlugin: 无界面环境（WSL2/CI 冒烟测试）
Q_IMPORT_PLUGIN(QXcbIntegrationPlugin)
Q_IMPORT_PLUGIN(QOffscreenIntegrationPlugin)
// 图片格式插件：用于从资源加载 .ico 图标（否则 QIcon(":/icon.ico") 返回空）
Q_IMPORT_PLUGIN(QICOPlugin)

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("kanchuan");
    app.setOrganizationName("kanchuan");
    app.setApplicationVersion("1.2.0");  // 界面功能版本，与 CHANGELOG.md 保持一致
    // 设置窗口图标（从 Qt 资源系统加载，嵌入可执行文件，绿色部署）
    app.setWindowIcon(QIcon(":/icon.ico"));

    // 调试：禁用 lastWindowClosed 自动退出（WSLg 下可能误触发）
    QApplication::setQuitOnLastWindowClosed(false);

    MainWindow w;
    w.show();
    // WSLg/某些窗口管理器下窗口可能不在前台，显式置前激活
    w.raise();
    w.activateWindow();

    qDebug("kanchuan: entering event loop...");
    int ret = app.exec();
    qDebug("kanchuan: event loop exited with code %d", ret);
    return ret;
}
