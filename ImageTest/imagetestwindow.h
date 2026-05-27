#ifndef IMAGETESTWINDOW_H
#define IMAGETESTWINDOW_H

#include <QWidget>

class ImageTestWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ImageTestWindow(QWidget *parent = nullptr);

signals:











private:
    QSize _size  = QSize(800,600);
    QStringList imlist = QStringList({"G:Qt/1.jpg",
                                      "G:Qt/2.jpg",
                                      "G:Qt/3.jpg"});
};

#endif // IMAGETESTWINDOW_H
