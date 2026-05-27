#ifndef CANVASWIDGET_H
#define CANVASWIDGET_H

#include <QWidget>


class PaintCache;
class CanvasWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CanvasWidget(QWidget *parent = nullptr);

    void loadSetting();
    void saveSetting();

signals:


protected:
    void paintEvent(QPaintEvent *event);
    void closeEvent(QCloseEvent *event);


private:
    PaintCache *m_paintcache = nullptr;

};

#endif // CANVASWIDGET_H
