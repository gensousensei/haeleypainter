#include "mframe.h"
#include <QPainter>
#include <QDebug>
#include <QCursor>
#include <QApplication>

// ==========================================
// GrabWidget 实现
// ==========================================

GrabWidget::GrabWidget(MFrame *parent, ResizeDirection dir)
    : QWidget(parent), m_frame(parent), m_dir(dir), m_useTexture(false), m_isDragging(false)
{
    // 设置鼠标样式
    switch (m_dir) {
    case ResizeDirection::Left:
    case ResizeDirection::Right:
        setCursor(Qt::SizeHorCursor);
        break;
    case ResizeDirection::Top:
    case ResizeDirection::Bottom:
        setCursor(Qt::SizeVerCursor);
        break;
    case ResizeDirection::TopLeft:
    case ResizeDirection::BottomRight:
        setCursor(Qt::SizeFDiagCursor);
        break;
    case ResizeDirection::TopRight:
    case ResizeDirection::BottomLeft:
        setCursor(Qt::SizeBDiagCursor);
        break;
    default:
        setCursor(Qt::ArrowCursor);
    }
}

void GrabWidget::setGrabWidth(int w) {
    // 实际尺寸由 MFrame 的 layoutGrabs 控制，这里只做标记或重绘
    update();
}

void GrabWidget::setCustomImage(const QImage &img) {
    m_texture = img;
    m_useTexture = !img.isNull();
    update();
}

void GrabWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    if (m_useTexture) {
        painter.drawImage(rect(), m_texture);
    } else {
        // 默认 128 半透明黑色
//        painter.fillRect(rect(), QColor(150, 150, 150, 128));

        QLinearGradient grad;
        grad.setColorAt(0,QColor(0,0,0,0));
        grad.setColorAt(0.5,QColor(0,0,0,30));
        grad.setColorAt(1,QColor(0,0,0,120));

        QRadialGradient radialGrad;
        radialGrad.setColorAt(0.0, QColor(0, 0, 0, 120));   // 中心最深（可调低到 120~160）
        radialGrad.setColorAt(0.5, QColor(0, 0, 0, 30));    // 中间过渡
        radialGrad.setColorAt(1.0, QColor(0, 0, 0, 0));     // 边缘完全透明

        switch (m_dir) {
        case ResizeDirection::Left:
            grad.setStart(QPointF(0,0));
            grad.setFinalStop(QPointF(rect().width(),0));
            painter.fillRect(rect(), QBrush(grad));
            break;
        case ResizeDirection::Right:
            grad.setStart(QPointF(rect().width(),0));
            grad.setFinalStop(QPointF(0,0));
            painter.fillRect(rect(), QBrush(grad));
            break;
        case ResizeDirection::Top:
            grad.setStart(QPointF(0,0));
            grad.setFinalStop(QPointF(0,rect().height()));
            painter.fillRect(rect(), QBrush(grad));
            break;
        case ResizeDirection::Bottom:
            grad.setStart(QPointF(0,rect().height()));
            grad.setFinalStop(QPointF(0,0));
            painter.fillRect(rect(), QBrush(grad));
            break;

        case ResizeDirection::BottomRight:
            radialGrad.setCenter(QPointF(0, 0));
            radialGrad.setFocalPoint(QPointF(0, 0));
            radialGrad.setRadius(qMin(rect().width(), rect().height()));
            painter.fillRect(rect(), QBrush(radialGrad));
            break;

        case ResizeDirection::BottomLeft:
            radialGrad.setCenter(QPointF(rect().width(), 0));
            radialGrad.setFocalPoint(QPointF(rect().width(), 0));
            radialGrad.setRadius(qMin(rect().width(), rect().height()));
            painter.fillRect(rect(), QBrush(radialGrad));
            break;

        case ResizeDirection::TopLeft:
            radialGrad.setCenter(QPointF(rect().width(), rect().height()));
            radialGrad.setFocalPoint(QPointF(rect().width(), rect().height()));
            radialGrad.setRadius(qMin(rect().width(), rect().height()));
            painter.fillRect(rect(), QBrush(radialGrad));
            break;

        case ResizeDirection::TopRight:
            radialGrad.setCenter(QPointF(0, rect().height()));
            radialGrad.setFocalPoint(QPointF(0, rect().height()));
            radialGrad.setRadius(qMin(rect().width(), rect().height()));
            painter.fillRect(rect(), QBrush(radialGrad));
            break;
        default:
            break;
        }

    }
}

/*
void GrabWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = true;
        m_dragPos = event->globalPos();
    }
}
*/

void GrabWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = true;
        m_dragPos = event->globalPos(); // 记录按下时的鼠标位置
        m_initialRect = m_frame->geometry(); // 记录按下时的窗口状态
    }
}


void GrabWidget::mouseMoveEvent(QMouseEvent *event) {
    if (!m_isDragging) return;

    QPoint totalDelta = event->globalPos() - m_dragPos;
    QRect newRect = m_initialRect;

    // 计算最小物理尺寸
    int minW = 20 + m_frame->m_borderWidth * 2;
    int minH = 20 + m_frame->m_borderWidth * 2;
    if (m_frame->m_titleBar) {
        if (m_frame->m_titlePos == TitlePosition::Top) minH += m_frame->m_titleBar->height();
        else minW += m_frame->m_titleBar->width();
    }

    // 根据方向应用总偏移
    switch (m_dir) {
    case ResizeDirection::Left:
        newRect.setLeft(m_initialRect.left() + totalDelta.x());
        break;
    case ResizeDirection::Right:
        newRect.setRight(m_initialRect.right() + totalDelta.x());
        break;
    case ResizeDirection::Top:
        newRect.setTop(m_initialRect.top() + totalDelta.y());
        break;
    case ResizeDirection::Bottom:
        newRect.setBottom(m_initialRect.bottom() + totalDelta.y());
        break;
    case ResizeDirection::TopLeft:
        newRect.setTopLeft(m_initialRect.topLeft() + totalDelta);
        break;
    case ResizeDirection::TopRight:
        newRect.setTopRight(m_initialRect.topRight() + totalDelta);
        break;
    case ResizeDirection::BottomLeft:
        newRect.setBottomLeft(m_initialRect.bottomLeft() + totalDelta);
        break;
    case ResizeDirection::BottomRight:
        newRect.setBottomRight(m_initialRect.bottomRight() + totalDelta);
        break;
    default: break;
    }

    // 检查并修正矩形，确保不小于最小尺寸，同时不发生坐标漂移
    if (newRect.width() < minW) {
        if (m_dir == ResizeDirection::Left || m_dir == ResizeDirection::TopLeft || m_dir == ResizeDirection::BottomLeft) {
            newRect.setLeft(newRect.right() - minW + 1);
        } else {
            newRect.setWidth(minW);
        }
    }

    if (newRect.height() < minH) {
        if (m_dir == ResizeDirection::Top || m_dir == ResizeDirection::TopLeft || m_dir == ResizeDirection::TopRight) {
            newRect.setTop(newRect.bottom() - minH + 1);
        } else {
            newRect.setHeight(minH);
        }
    }

    m_frame->setGeometry(newRect);
}

void GrabWidget::mouseReleaseEvent(QMouseEvent *) {
    m_isDragging = false;
}

// ==========================================
// MFrame 实现
// ==========================================

MFrame::MFrame(QWidget *parent)
    : QWidget(parent),
      m_mainWidget(nullptr),
      m_titleBar(nullptr),
      m_titlePos(TitlePosition::Top),
      m_borderWidth(10),
      m_mainWidgetResizable(true),
      m_titleDragging(false)
{
    // 无边框窗口
    setWindowFlags(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    // 初始化默认 MainWidget (不透明 QLabel)
    QLabel *defaultMain = new QLabel(this);
    defaultMain->setStyleSheet("background-color: white; color: black; border: 1px solid gray;");
    defaultMain->setText("Default MainWidget (400x300)");
    defaultMain->setAlignment(Qt::AlignCenter);
    defaultMain->resize(400, 300); // 初始大小


    initUI();

    // 应用默认组件
    setMainWidget(defaultMain);

    // 初始化默认 TitleBar (黑色, 24px)
    QLabel *defaultTitle = new QLabel();

    defaultTitle->setStyleSheet("background-color: rgba(255, 255, 255,255); color: black;");
    defaultTitle->setText("  MFrame Title");
    defaultTitle->setFixedHeight(30);

    setTitleBar(defaultTitle, TitlePosition::Top);

    resize(800,600);
}

void MFrame::initUI() {
    // 创建8个方向的GrabWidget
    m_grabs[ResizeDirection::Left] = new GrabWidget(this, ResizeDirection::Left);
    m_grabs[ResizeDirection::Right] = new GrabWidget(this, ResizeDirection::Right);
    m_grabs[ResizeDirection::Top] = new GrabWidget(this, ResizeDirection::Top);
    m_grabs[ResizeDirection::Bottom] = new GrabWidget(this, ResizeDirection::Bottom);
    m_grabs[ResizeDirection::TopLeft] = new GrabWidget(this, ResizeDirection::TopLeft);
    m_grabs[ResizeDirection::TopRight] = new GrabWidget(this, ResizeDirection::TopRight);
    m_grabs[ResizeDirection::BottomLeft] = new GrabWidget(this, ResizeDirection::BottomLeft);
    m_grabs[ResizeDirection::BottomRight] = new GrabWidget(this, ResizeDirection::BottomRight);
}

void MFrame::setBorderWidth(int w) {
    m_borderWidth = w;
    updateLayout();
}

void MFrame::setGrabImage(const QImage &img) {
    for (auto grab : m_grabs) {
        grab->setCustomImage(img);
    }
}

void MFrame::setMainWidget(QWidget *widget) {
    if (!widget) return;
    if (m_mainWidget && m_mainWidget != widget) {
        m_mainWidget->hide(); // 或者 delete，视生命周期管理而定
    }

    m_mainWidget = widget;
    m_mainWidget->setParent(this);
    m_mainWidget->show();
    m_mainWidget->lower(); // 位于最底层
    updateLayout();
}

void MFrame::addOverlayWidget(QWidget *widget, const QPoint &pos) {
    if (!widget) return;
    widget->setParent(this);
    widget->move(pos);
    widget->show();
    widget->raise(); // 位于上层
    // Overlay 不随 MFrame 尺寸关联，因此不放入 updateLayout 计算
}

void MFrame::setTitleBar(QWidget *widget, TitlePosition pos) {
    if (!widget) return;

    // 移除旧标题栏的事件过滤
    if (m_titleBar) {
        m_titleBar->removeEventFilter(this);
        m_titleBar->hide();
    }

    m_titleBar = widget;
    m_titlePos = pos;
    m_titleBar->setParent(this);
    m_titleBar->installEventFilter(this); // 安装过滤器以处理拖拽
    m_titleBar->show();
    m_titleBar->raise(); // 确保在 MainWidget 之上

    updateLayout();
}

void MFrame::setMainWidgetResizable(bool resizable) {
    m_mainWidgetResizable = resizable;
    updateLayout();
}

// 核心布局计算
void MFrame::updateLayout() {
    layoutGrabs();
    layoutTitleBar();
    layoutMainWidget();
}

void MFrame::resizeEvent(QResizeEvent *event) {
    Q_UNUSED(event);
    updateLayout();
}

void MFrame::layoutGrabs() {
    int w = width();
    int h = height();
    int b = m_borderWidth;

    // 角落
    m_grabs[ResizeDirection::TopLeft]->setGeometry(0, 0, b, b);
    m_grabs[ResizeDirection::TopRight]->setGeometry(w - b, 0, b, b);
    m_grabs[ResizeDirection::BottomLeft]->setGeometry(0, h - b, b, b);
    m_grabs[ResizeDirection::BottomRight]->setGeometry(w - b, h - b, b, b);

    // 边
    m_grabs[ResizeDirection::Top]->setGeometry(b, 0, w - 2 * b, b);
    m_grabs[ResizeDirection::Bottom]->setGeometry(b, h - b, w - 2 * b, b);
    m_grabs[ResizeDirection::Left]->setGeometry(0, b, b, h - 2 * b);
    m_grabs[ResizeDirection::Right]->setGeometry(w - b, b, b, h - 2 * b);
}

void MFrame::layoutTitleBar() {
    if (!m_titleBar) return;

    int b = m_borderWidth;
    int w = width();
    int h = height();

    // 标题栏在边框内部，不与Grab相交
    if (m_titlePos == TitlePosition::Top) {
        int titleH = m_titleBar->height(); // 保持原高度或固定高度
        if (titleH == 0) titleH = 24;
        m_titleBar->setGeometry(b, b, w - 2 * b, titleH);
    } else if (m_titlePos == TitlePosition::Left) {
        int titleW = m_titleBar->width();
        if (titleW == 0) titleW = 24;
        m_titleBar->setGeometry(b, b, titleW, h - 2 * b);
    } else if (m_titlePos == TitlePosition::Right) {
        int titleW = m_titleBar->width();
        if (titleW == 0) titleW = 24;
        m_titleBar->setGeometry(w - b - titleW, b, titleW, h - 2 * b);
    }
}

void MFrame::layoutMainWidget() {
    if (!m_mainWidget || !m_mainWidgetResizable) return;

    int b = m_borderWidth;
    int w = width();
    int h = height();

    // 可用区域起始点
    int x = b;
    int y = b;
    int availW = w - 2 * b;
    int availH = h - 2 * b;

    // 减去 TitleBar 占用的空间
    if (m_titleBar) {
        if (m_titlePos == TitlePosition::Top) {
            int titleH = m_titleBar->height();
            y += titleH;
            availH -= titleH;
        } else if (m_titlePos == TitlePosition::Left) {
            int titleW = m_titleBar->width();
            x += titleW;
            availW -= titleW;
        } else if (m_titlePos == TitlePosition::Right) {
            int titleW = m_titleBar->width();
            availW -= titleW;
        }
    }

    // 最小尺寸逻辑计算 (计算逻辑由 MFrame 自行实现)
    if (availW < m_minMainSize) availW = m_minMainSize;
    if (availH < m_minMainSize) availH = m_minMainSize;

    // MainWidget 不与 Grab 相交
    m_mainWidget->setGeometry(x, y, availW, availH);
}

// 标题栏拖拽逻辑 (通过事件过滤器实现)
bool MFrame::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_titleBar) {
        if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent *me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                m_titleDragging = true;
                m_titleDragPos = me->globalPos() - frameGeometry().topLeft();
                return true; // 拦截
            }
        } else if (event->type() == QEvent::MouseMove) {
            QMouseEvent *me = static_cast<QMouseEvent*>(event);
            if (m_titleDragging) {
                move(me->globalPos() - m_titleDragPos);
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            m_titleDragging = false;
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
