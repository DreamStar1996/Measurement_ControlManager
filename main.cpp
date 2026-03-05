#include "Frm_Index.h"
#include "quihelper.h"

#include <QApplication>
#include <QNetworkProxy>
#include <QIcon>

int main(int argc, char *argv[])
{
#if (QT_VERSION >= QT_VERSION_CHECK(5,14,0))
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::Floor);
#endif

    QApplication a(argc, argv);

    a.setStyleSheet("QWidget { font-family: 'KaiTi'; font-size: 12pt; }");

    //设置中文编码
#if (QT_VERSION <= QT_VERSION_CHECK(5,0,0))
#if _MSC_VER
    QTextCodec *codec = QTextCodec::codecForName("GBK");
#else
    QTextCodec *codec = QTextCodec::codecForName("UTF-8");
#endif
    QTextCodec::setCodecForLocale(codec);
    QTextCodec::setCodecForCStrings(codec);
    QTextCodec::setCodecForTr(codec);
#else
    QTextCodec *codec = QTextCodec::codecForName("UTF-8");
    QTextCodec::setCodecForLocale(codec);
#endif

    QUIHelper::initAll();
    App_DBBase::ConfigFile = QString("%1/%2.ini").arg(QUIHelper::appPath(), QUIHelper::appName());
    App_DBBase::readConfig();

    Frm_Index w;
    w.setWindowTitle(QString("测控设备管理平台 V1.0"));

    // 设置正确的窗口标志（包含Qt::Window）
    w.setWindowFlags(Qt::Window | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);

    // 先居中再最大化（保持全屏效果）
    QUIHelper::setFormInCenter(&w);
    w.showMaximized();

    return a.exec();
}

QStringList sampleImages = {
    "F:/0_WeiChen_Program/Program_CeKong/CeKong_FrmCortol/Measurement_ControlManager_1011/bin/images/Composition_Cabinet/1.png",  // 替换为实际图片路径
    "F:/0_WeiChen_Program/Program_CeKong/CeKong_FrmCortol/Measurement_ControlManager_1011/bin/images/Composition_Cabinet/2.png",
    "F:/0_WeiChen_Program/Program_CeKong/CeKong_FrmCortol/Measurement_ControlManager_1011/bin/images/Composition_Cabinet/3.png",
    "F:/0_WeiChen_Program/Program_CeKong/CeKong_FrmCortol/Measurement_ControlManager_1011/bin/images/Composition_Cabinet/4.png",
};
