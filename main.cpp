

#include <QApplication>
#include <imageexam/ex_image_test.h>
#include <mem/TestBlockpool.h>

#include <ui/test_ui.h>

#include <mem/TestMemclipPool.h>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

//    Test_Ui tu;

//         MemPoolTest::runAll();

//    BlockPoolTester::runAllTests();

    ex_image_test extest;

    return a.exec();
}
