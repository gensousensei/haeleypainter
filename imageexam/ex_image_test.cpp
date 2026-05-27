#include "ex_image_test.h"
#include <QDebug>
#include "ex_imagefunc.h"
#include <omp.h>

#include "debug.h"

ex_image_test::ex_image_test()
{

    qDebug() << "当前可用的最大线程数:" << omp_get_max_threads();


    test1();
}

void ex_image_test::test1()
{
    QLabel* displayLabel1 = new QLabel;
    QLabel* displayLabel2 = new QLabel;
    QLabel* displayLabel3 = new QLabel;

    displayLabel1->setWindowTitle("1");
    displayLabel2->setWindowTitle("2");
    displayLabel3->setWindowTitle("3");

    RunPixelPipelineTest_2(displayLabel1,QImage("G:/Qt/tp1.jpg"));
    qDebug()  << BlockPool::query_total_free_nodes()<<BlockPool::query_total_allocated_nodes();
    displayLabel1->show();


    RunPixelPipelineTest_2(displayLabel2,QImage("G:/Qt/tp1.jpg"));
    qDebug()  << BlockPool::query_total_free_nodes()<<BlockPool::query_total_allocated_nodes();

//    displayLabel2->show();


    RunPixelPipelineTest_2(displayLabel3,QImage("G:/Qt/tp1.jpg"));

//    displayLabel3->show();
    qDebug()  << BlockPool::query_total_free_nodes()<<BlockPool::query_total_allocated_nodes();

}


void ex_image_test::test2()
{//并发测试
    QLabel* displayLabel2 = new QLabel;
    QLabel* displayLabel4 = new QLabel;

    displayLabel2->setWindowTitle("2");
    displayLabel4->setWindowTitle("4");



    RunPixelPipelineTest_2(displayLabel2,QImage("G:/Qt/tp1.jpg"));
    displayLabel2->show();


    RunPixelPipelineTest_4(displayLabel4,QImage("G:/Qt/tp1.jpg"));
    displayLabel4->show();

}

void ex_image_test::test3()
{
    QLabel* displayLabel5 = new QLabel;

    displayLabel5->setWindowTitle("5");



    RunPixelPipelineTest_5(displayLabel5,QImage("G:/Qt/tp1.jpg"));
    displayLabel5->show();
}

void ex_image_test::test4()
{
    RunPixelPipelineTest_6(QImage("G:/Qt/tp1.jpg"));

}


void ex_image_test::RunPixelPipelineTest_1(QLabel* displayLabel, const QImage& inputImg) {
    // 1. 导入：QImage -> Raw8 (起点)
    TileImage img = Ex_Imagefunc::Raw8fromQImage(inputImg, true);
    // 2. 转换：Raw8 -> Filter12 -> Comp15
    // 创建中间缓冲区
    ets
            TileImage imgF12(PixelType::Filter12);
    TileImage imgC15(PixelType::Comp15);

    // 执行流水线
    Ex_Imagefunc::convertRaw8ToFilter12(img, imgF12, true);
    Ex_Imagefunc::convertFilter12ToComp15(imgF12, imgC15, true);

    // 3. 逆向转换：Comp15 -> Filter12 -> Raw8 (终点)
    TileImage imgF12_back(PixelType::Filter12);
    TileImage imgR8_final(PixelType::Raw8);

    Ex_Imagefunc::convertComp15ToFilter12(imgC15, imgF12_back, true);
    Ex_Imagefunc::convertFilter12ToRaw8(imgF12_back, imgR8_final, true);
    eto
            // 4. 导出：Raw8 -> QImage
            // 使用输入原图的尺寸作为边界导出
            QImage result = Ex_Imagefunc::Raw8toQImageTileBound(img);

    // 在每个循环结束时检测
    //    qDebug()  << BlockPool::query_total_free_nodes();;


    // 5. 显示
    displayLabel->setPixmap(QPixmap::fromImage(result));
}

void ex_image_test::RunPixelPipelineTest_2(QLabel *displayLabel, const QImage &inputImg) {
    // 1. 导入
    TileImage* img = new TileImage(Ex_Imagefunc::Raw8fromQImage(inputImg, true));
    ets
            TileImage* imgF12 = new TileImage(PixelType::Filter12);
    TileImage* imgC15 = new TileImage(PixelType::Comp15);

    Ex_Imagefunc::convertRaw8ToFilter12(*img, *imgF12, true);
    Ex_Imagefunc::convertFilter12ToComp15(*imgF12, *imgC15, true);

    delete imgF12;
    //    qDebug() << "第一阶段回收后，空闲块数:" << BlockPool::query_total_free_nodes();

    TileImage* imgF12_back = new TileImage(PixelType::Filter12);
    TileImage* imgR8_final = new TileImage(PixelType::Raw8);

    Ex_Imagefunc::convertComp15ToFilter12(*imgC15, *imgF12_back, true);
    Ex_Imagefunc::convertFilter12ToRaw8(*imgF12_back, *imgR8_final, true);

    delete imgC15;
    delete imgF12_back;
    //    qDebug() << "第二阶段回收后，空闲块数:" << BlockPool::query_total_free_nodes();
    eto
            // 4. 导出
            QImage result = Ex_Imagefunc::Raw8toQImageTileBound(*imgR8_final);

    delete img;
    delete imgR8_final;

    displayLabel->setPixmap(QPixmap::fromImage(result));
}

void ex_image_test::RunPixelPipelineTest_3(QLabel *displayLabel, const QImage &inputImg) {
    // 1. 导入
    TileImage* img = new TileImage(Ex_Imagefunc::Raw8fromQImage(inputImg, true));
    // 2. 转换阶段
    TileImage* imgC15 = new TileImage(PixelType::Comp15);

    Ex_Imagefunc::convertRaw8ToComp15(*img, *imgC15, true);

    TileImage* imgR8_final = new TileImage(PixelType::Raw8);

    Ex_Imagefunc::convertComp15ToRaw8(*imgC15, *imgR8_final, true);


    QImage result = Ex_Imagefunc::Raw8toQImageTileBound(*imgR8_final);


    displayLabel->setPixmap(QPixmap::fromImage(result));
}

void ex_image_test::RunPixelPipelineTest_4(QLabel *displayLabel, const QImage &inputImg)
{
    TileImage* img = new TileImage(Ex_Imagefunc::Raw8fromQImage(inputImg, 0));
    ets
            TileImage* imgF12 = new TileImage(PixelType::Filter12);
    TileImage* imgC15 = new TileImage(PixelType::Comp15);

    Ex_Imagefunc::convertRaw8ToFilter12(*img, *imgF12, 0);
    Ex_Imagefunc::convertFilter12ToComp15(*imgF12, *imgC15, 0);

    delete imgF12;

    TileImage* imgF12_back = new TileImage(PixelType::Filter12);
    TileImage* imgR8_final = new TileImage(PixelType::Raw8);

    Ex_Imagefunc::convertComp15ToFilter12(*imgC15, *imgF12_back, 0);
    Ex_Imagefunc::convertFilter12ToRaw8(*imgF12_back, *imgR8_final, 0);

    delete imgC15;
    delete imgF12_back;
    eto
            // 4. 导出
            QImage result = Ex_Imagefunc::Raw8toQImageTileBound(*imgR8_final);

    delete img;
    delete imgR8_final;

    displayLabel->setPixmap(QPixmap::fromImage(result));
}

void ex_image_test::RunPixelPipelineTest_5(QLabel *displayLabel, const QImage &inputImg)
{
    ets
            TileImage32 img32 = Ex_Imagefunc::Pixel32fromQImage(inputImg, true);
    eto
            TileImage imgraw(PixelType::Raw8);
    Ex_Imagefunc::convertTileImage32ToRaw8(img32,imgraw);
    TileImage32 img32out;
    eto
            Ex_Imagefunc::convertRaw8ToTileImage32(imgraw,img32out);
    eto
            QImage result = Ex_Imagefunc::Pixel32toQImageTileBound(img32out);
    eto
            displayLabel->setPixmap(QPixmap::fromImage(result));

}

void ex_image_test::RunPixelPipelineTest_6(const QImage &inputImg)
{
    TileImage img = Ex_Imagefunc::Raw8fromQImage(inputImg, true);
    qDebug()  << MemPool::query_current_cached()<<MemPool::query_total_allocated();
ets
    for(int i= 0;i<100;i++){
        TileImage imgF12(PixelType::Filter12);
        TileImage imgC15(PixelType::Comp15);

        Ex_Imagefunc::convertRaw8ToFilter12(img, imgF12, true);
        Ex_Imagefunc::convertFilter12ToComp15(imgF12, imgC15, true);

        TileImage imgF12_back(PixelType::Filter12);
        TileImage imgR8_final(PixelType::Raw8);

        Ex_Imagefunc::convertComp15ToFilter12(imgC15, imgF12_back, true);
        Ex_Imagefunc::convertFilter12ToRaw8(imgF12_back, img, true);
//        qDebug()  << BlockPool::query_total_free_nodes()<<BlockPool::query_total_allocated_nodes();
//        qDebug()  << MemPool::query_current_cached()<<MemPool::query_total_allocated();

    }
eto
    qDebug()  << MemPool::query_current_cached()<<MemPool::query_total_allocated();

}

//blockpool有问题，重写。tilemap析构有问题。memclip不知道
