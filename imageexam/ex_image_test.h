#ifndef EX_IMAGE_TEST_H
#define EX_IMAGE_TEST_H

#include <QLabel>
#include <QImage>
#include <QRect>

class ex_image_test
{
public:
    ex_image_test();

    void test1();
    void test2();
    void test3();
    void test4();

    void RunPixelPipelineTest_1(QLabel *displayLabel, const QImage &inputImg);
    void RunPixelPipelineTest_2(QLabel *displayLabel, const QImage &inputImg);
    void RunPixelPipelineTest_3(QLabel *displayLabel, const QImage &inputImg);

    void RunPixelPipelineTest_4(QLabel *displayLabel, const QImage &inputImg);
    void RunPixelPipelineTest_5(QLabel *displayLabel, const QImage &inputImg);
    void RunPixelPipelineTest_6(const QImage &inputImg);

};



#endif // EX_IMAGE_TEST_H
