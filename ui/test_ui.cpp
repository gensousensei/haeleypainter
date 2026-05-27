#include "canvaswidget.h"
#include "mframe.h"
#include "test_ui.h"

#include <QLabel>

Test_Ui::Test_Ui(QObject *parent)
    : QObject{parent}
{
//    testCanvasWidget();


    testMFrame();
}

void Test_Ui::testCanvasWidget()
{

    CanvasWidget *cw = new CanvasWidget();
    cw->show();
}



void Test_Ui::testMFrame()
{
    MFrame *mf = new MFrame();


    QLabel *lb = new QLabel;
    lb->setPixmap(QPixmap::fromImage(QImage("G:/Qt/1.jpg")));
    lb->setStyleSheet("background-color: rgba(180, 180, 180, 128); color: white;");
    lb->setAlignment(Qt::AlignCenter);


    QLabel *lb2 = new QLabel;
    lb2->setAlignment(Qt::AlignCenter);
    lb2->setPixmap(QPixmap::fromImage(QImage("G:/Qt/2.jpg")));
    lb2->setStyleSheet("background-color: rgba(180, 180, 180, 128); color: white;");

    QLabel *lb3 = new QLabel;
    lb3->setAlignment(Qt::AlignCenter);
    lb3->setPixmap(QPixmap::fromImage(QImage("G:/Qt/3.jpg")));
    lb3->setStyleSheet("background-color: rgba(150, 180, 180, 128); color: white;");

    mf->setMainWidget(lb);

    MFrame *mf2 = new MFrame(lb);
    mf2->setMainWidget(lb2);
    mf2->setGeometry(100,100,200,200);

    MFrame *mf3 = new MFrame(lb);
    mf3->setMainWidget(lb3);
    mf3->setGeometry(300,100,200,200);


    mf->show();
    mf2->show();
    mf3->show();


}
