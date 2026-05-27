#include "canvaswidget.h"

#include <QSettings>
#include <QPainter>
#include <QCoreApplication>
#include <QCloseEvent>
#include <QMoveEvent>
#include <QResizeEvent>

CanvasWidget::CanvasWidget(QWidget *parent)
    : QWidget{parent}
{
    loadSetting();
}

void CanvasWidget::paintEvent(QPaintEvent *event)
{
    //
    QPainter pa(this);
    pa.fillRect(this->rect(),Qt::white);
}




void CanvasWidget::loadSetting()
{
    // 获取程序运行目录下的 config.ini 路径
    QString path = QCoreApplication::applicationDirPath() + "/config.ini";

    // 使用 QSettings::IniFormat 指定格式
    QSettings settings(path, QSettings::IniFormat);

    // 恢复几何状态
    if (settings.contains("geometry")) {
        restoreGeometry(settings.value("geometry").toByteArray());
    }
}

void CanvasWidget::saveSetting()
{
    QString path = QCoreApplication::applicationDirPath() + "/config.ini";
    QSettings settings(path, QSettings::IniFormat);

    // saveGeometry() 会保存位置、大小以及最大化等状态
    settings.setValue("geometry", saveGeometry());
}


void CanvasWidget::closeEvent(QCloseEvent *event)
{
    // 在窗口关闭前保存位置
    saveSetting();

    // 接受事件，允许窗口正常关闭
    event->accept();
}

