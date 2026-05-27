QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    ImageTest/imagetestwindow.cpp \
    image/pixel.cpp \
    imageexam/ex_image_test.cpp \
    imageexam/ex_imagefunc.cpp \
    main.cpp \
    math/math_utils.cpp \
    math/matrix.cpp \
    math/point.cpp \
    math/rect.cpp \
    mem/memclip.cpp \
    ui/canvaswidget.cpp \
    ui/mframe.cpp \
    ui/test_ui.cpp

HEADERS += \
    ImageTest/imagetestwindow.h \
    image/pixel.h \
    image/tile.h \
    image/tilebase.h \
    image/tileimage.h \
    image/transform_image.h \
    image/transform_sampler.h \
    image/transform_tile.h \
    imageexam/debug.h \
    imageexam/ex_image_test.h \
    imageexam/ex_imagefunc.h \
    math/math_utils.h \
    math/matrix.h \
    math/point.h \
    math/quad.h \
    math/rect.h \
    mem/TestBlockpool.h \
    mem/TestMemclipPool.h \
    mem/blockpool.h \
    mem/memclip.h \
    ui/canvaswidget.h \
    ui/mframe.h \
    ui/test_ui.h\
    todo


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

QT += concurrent


INCLUDEPATH += $$PWD/image
INCLUDEPATH += $$PWD/mem
INCLUDEPATH += $$PWD/math


# 自动判断编译器并开启 OpenMP 支持

# 1. 如果是 MSVC 编译器 (Windows)
win32-msvc* {
    QMAKE_CXXFLAGS += /openmp
    QMAKE_CFLAGS   += /openmp
}

# 2. 如果是 MinGW 编译器 (Windows) 或 GCC/Clang (Linux/macOS)
linux*|win32-g++*|macx {
    QMAKE_CXXFLAGS += -fopenmp
    QMAKE_CFLAGS   += -fopenmp
    LIBS           += -fopenmp
}
