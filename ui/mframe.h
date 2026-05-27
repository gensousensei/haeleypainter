#ifndef MFRAME_H
#define MFRAME_H

#include <QWidget>
#include <QEvent>
#include <QMouseEvent>
#include <QLabel>
#include <QImage>
#include <QMap>

// 拖拽边框方向枚举
enum class ResizeDirection {
    None, Left, Top, Right, Bottom,
    TopLeft, TopRight, BottomLeft, BottomRight
};

// 标题栏方位枚举
enum class TitlePosition {
    Top, Left, Right
};

class MFrame;

// 1. 拖拽边框控件 Grab
class GrabWidget : public QWidget {
    Q_OBJECT
public:
    explicit GrabWidget(MFrame *parent, ResizeDirection dir);
    void setGrabWidth(int w);
    void setCustomImage(const QImage &img);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    MFrame *m_frame;
    ResizeDirection m_dir;
    QImage m_texture;
    bool m_useTexture;
    QPoint m_dragPos;
    bool m_isDragging;

    QRect m_initialRect; // 记录按下瞬间的窗口位置和大小
};

// 2. MFrame 主控件
class MFrame : public QWidget {
    Q_OBJECT
public:
    explicit MFrame(QWidget *parent = nullptr);

    // 设置边框宽度 (默认为6)
    void setBorderWidth(int w);

    // 设置 MainWidget
    void setMainWidget(QWidget *widget);

    // 添加叠加小部件 (锚定左上角)
    void addOverlayWidget(QWidget *widget, const QPoint &pos);

    // 设置标题栏
    void setTitleBar(QWidget *widget, TitlePosition pos = TitlePosition::Top);

    // 设置边框贴图
    void setGrabImage(const QImage &img);

    // 更新 MainWidget 布局的逻辑函数
    void updateLayout();

    // 允许外部控制是否启用 MainWidget 的自动调整
    void setMainWidgetResizable(bool resizable);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override; // 用于处理TitleBar拖拽

private:
    void initUI();
    void layoutGrabs();
    void layoutTitleBar();
    void layoutMainWidget();

private:
    // 组件
    QMap<ResizeDirection, GrabWidget*> m_grabs;
    QWidget *m_mainWidget;
    QWidget *m_titleBar;
    TitlePosition m_titlePos;

    // 属性
    int m_borderWidth;
    bool m_mainWidgetResizable;
    QPoint m_titleDragPos;
    bool m_titleDragging;

    // 默认最小尺寸限制
    const int m_minMainSize = 20;

    friend class GrabWidget;
};

#endif // MFRAME_H
