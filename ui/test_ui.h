#ifndef TEST_UI_H
#define TEST_UI_H

#include <QObject>

class Test_Ui : public QObject
{
    Q_OBJECT
public:
    explicit Test_Ui(QObject *parent = nullptr);

    void testCanvasWidget();


    void testMFrame();


protected:

private:


};

#endif // TEST_UI_H
