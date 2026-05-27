/**
 * MemPool 功能与稳定性测试项：
 * 1. 基础分配/回收测试：验证 MemClip 的 data() 指针对齐及 info 存储正确性。
 * 2. 桶边界测试：验证刚好等于、略小于、略大于桶大小的内存申请。
 * 3. 大对象测试：申请超过 BUCKET_SIZES 最大值的内存。
 * 4. 多线程压力测试：10个线程同时高频申请与释放，检查是否存在死锁或崩溃。
 * 5. 跨线程生存期测试：线程A分配内存，线程B释放内存，模拟生产/消费者模型。
 * 6. 智能释放测试：调用 smartRelease 观察是否能正确回收 marked 为 can_release 的块。
 */

#include <QCoreApplication>
#include <QDebug>
#include <QThread>
#include <QVector>
#include <QtConcurrent>
#include <QElapsedTimer>

#include "memclip.h"
// 假设上述内存池代码已包含或在此处定义

class MemPoolTest {
public:
    static void runAll() {
        qDebug() << "========== Start MemPool Comprehensive Test ==========";

        testBasic();
        testBoundaries();
        testMultiThreadedSpike();
        testCrossThreadRelease();
        testSmartRelease();

        qDebug() << "========== All Tests Completed Successfully ==========";
    }

private:
    // 1. 基础测试
    static void testBasic() {
        qDebug() << "[Test] Basic Take/Save...";
        int size = 100;
        MemClip* mc = MemPool::take(size);

        if (!mc) {
            qFatal("Basic allocation failed!");
        }

        // 验证地址对齐（8字节对齐）
        quintptr addr = reinterpret_cast<quintptr>(mc->data());
        if (addr % 8 != 0) {
            qWarning() << "Alignment Warning: Data pointer is not 8-byte aligned at" << addr;
        }

        // 验证大小记录
        if (mc->size() < size) {
            qFatal("MemClip size record error!");
        }

        MemPool::save(mc);
        if (mc != nullptr) qFatal("Pointer should be null after save()");
        qDebug() << " -> Passed.";
    }

    // 2. 边界测试
    static void testBoundaries() {
        qDebug() << "[Test] Bucket Boundaries...";

        // 刚好是桶大小 (16字节)
        MemClip* mc1 = MemPool::take(16);
        // 略大于最大桶 (91520字节)
        MemClip* mc2 = MemPool::take(100000);

        if (mc1->size() != 16) qFatal("Boundary 16B failed");
        if (mc2->size() != 100000 || !mc2->can_release()) qFatal("Large object allocation failed");

        MemPool::save(mc1);
        MemPool::save(mc2);
        qDebug() << " -> Passed.";
    }

    // 3. 多线程压力测试
    static void testMultiThreadedSpike() {
        qDebug() << "[Test] Multi-threaded Concurrent Spike (10 threads)...";
        QElapsedTimer timer;
        timer.start();

        const int threadCount = 10;
        const int iterations = 5000;
        QVector<QFuture<void>> futures;

        for (int i = 0; i < threadCount; ++i) {
            futures.push_back(QtConcurrent::run([=]() {
                for (int j = 0; j < iterations; ++j) {
                    // 随机申请不同大小
                    int s = (j % 2 == 0) ? 64 : 2048;
                    MemClip* mc = MemPool::take(s);
                    // 模拟耗时
                    if (j % 100 == 0) QThread::msleep(1);
                    MemPool::save(mc);
                }
            }));
        }

        for (auto& f : futures) f.waitForFinished();
        qDebug() << " -> Concurrent Spike Finished in" << timer.elapsed() << "ms.";
    }

    // 4. 跨线程释放测试
    static void testCrossThreadRelease() {
        qDebug() << "[Test] Cross-thread Production/Consumption...";

        MemClip* mc = nullptr;

        // 线程A 分配
        QFuture<MemClip*> producer = QtConcurrent::run([]() {
            return MemPool::take(512);
        });
        mc = producer.result();

        // 线程B 释放
        QFuture<void> consumer = QtConcurrent::run([&]() {
            MemPool::save(mc);
        });
        consumer.waitForFinished();

        if (mc != nullptr) qFatal("Cross-thread save failed to nullify pointer");
        qDebug() << " -> Passed.";
    }

    // 5. 智能释放测试
    static void testSmartRelease() {
        qDebug() << "[Test] Smart Release (Dynamic blocks)...";

        // 申请一个大块（会标记为 can_release）
        MemClip* mc = MemPool::take(5000);
        int size = mc->size();
        MemPool::save(mc); // 回收到桶里

        // 执行释放
        MemPool::release(1.0f); // 尝试回收所有可释放的空闲块

        // 再次申请，看是否能稳定运行
        mc = MemPool::take(5000);
        if (!mc) qFatal("Take after release failed");
        MemPool::save(mc);

        qDebug() << " -> Passed.";
    }
};

// 在 main.cpp 中调用：
// int main(int argc, char *argv[]) {
//     QCoreApplication a(argc, argv);
//     MemPoolTest::runAll();
//     return 0; // 或者 a.exec();
// }
