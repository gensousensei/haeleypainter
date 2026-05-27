
#ifndef DEBUG_H
#define DEBUG_H

#pragma once

#include <QDebug>
#include <QElapsedTimer>
#define chk qDebug()

#define ets \
    chk<<">-------";\
    QElapsedTimer elapsedtimer; \
    elapsedtimer.start();

#define eto \
    chk<<">--"<<(elapsedtimer.nsecsElapsed()/1000000)\
    <<elapsedtimer.nsecsElapsed();\
    elapsedtimer.restart();

#define etr \
    elapsedtimer.restart();

#endif // DEBUG_H
