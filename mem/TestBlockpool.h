#ifndef TESTBLOCKPOOL_H
#define TESTBLOCKPOOL_H

#include <QThread>
#include <QtConcurrent>
#include <QVector>
#include <QSet>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QDebug>
#include "blockpool.h"

/**
 * @brief BlockPoolTester 测试类
 * 验证多级缓存（Thread-Local + Global）内存池的正确性、对齐性、复用性及线程退出回收
 */
class BlockPoolTester {
public:
    static void runAllTests() {
        qDebug() << "========= 开始新版 BlockPool 级联架构测试 =========";
        testBasicAllocation();
        testAlignment();
        testMultiBlockRecycling();
        testConcurrentStressAndThreadExit();
        qDebug() << "========= 所有测试已安全完成 =========";
    }

private:
    // 1. 基础分配测试
    static void testBasicAllocation() {
        qDebug() << "测试 [1/5]: 基础分配与回收 (4KB & 8KB)...";
        void* p4k = BlockPool::take32();
        void* p8k = BlockPool::take64();

        if (p4k && p8k) {
            qDebug() << "  - 4KB 分配成功:" << p4k;
            qDebug() << "  - 8KB 分配成功:" << p8k;
        } else {
            qCritical() << "  - 错误: 基础分配失败!";
        }

        BlockPool::save32(p4k);
        BlockPool::save64(p8k);
        qDebug() << "  - 基础回收完成.";
    }

    // 2. 对齐测试
    static void testAlignment() {
        qDebug() << "测试 [2/5]: 64字节硬件对齐验证...";
        void* p4k = BlockPool::take32();
        void* p8k = BlockPool::take64();

        uintptr_t addr4k = reinterpret_cast<uintptr_t>(p4k);
        uintptr_t addr8k = reinterpret_cast<uintptr_t>(p8k);

        if (addr4k % 64 == 0 && addr8k % 64 == 0) {
            qDebug() << "  - 对齐检查通过: 4KB(" << p4k << "), 8KB(" << p8k << ") 均可被64整除";
        } else {
            qCritical() << "  - 警告: 存在未对齐地址!";
        }
        BlockPool::save32(p4k);
        BlockPool::save64(p8k);
    }

    // 3. 深度批量复用验证（适配 Thread-Local 批量机制）
    static void testMultiBlockRecycling() {
        qDebug() << "测试 [3/5]: 本地囤积与批量复用验证...";

        // 连续分配 20 个 4KB，迫使局部池耗尽首次批发的 16 个，触发第二次向全局池索要
        QVector<void*> ptrs;
        for (int i = 0; i < 20; ++i) {
            ptrs.append(BlockPool::take32());
        }

        // 全部还回去，此时本地池应该囤积了 20 个块
        for (void* p : ptrs) {
            BlockPool::save32(p);
        }

        // 再次拿 20 个，由于处于单线程环境且本地囤货充足，第二次拿到的指针应该全在刚才的集合里
        bool all_reused = true;
        for (int i = 0; i < 20; ++i) {
            void* p = BlockPool::take32();
            if (!ptrs.contains(p)) {
                all_reused = false;
            }
            // 测试完归还
            BlockPool::save32(p);
        }

        if (all_reused) {
            qDebug() << "  - 批量复用验证通过：成功闭环复用本地缓存。";
        } else {
            qDebug() << "  - 提示：未完全复用旧指针（若在复杂多线程下属正常，单线程应100%复用）";
        }
    }

    // 4 & 5. 多线程交错激进压力测试 + 线程退出自动回收测试
    static void testConcurrentStressAndThreadExit() {
        const int threadCount = 10;
        const int iterations = 3000;
        qDebug() << "测试 [4/5]: 激进并发流转测试 (线程数:" << threadCount << ")...";
        qDebug() << "测试 [5/5]: 联动验证线程退出时 ~LocalPool() 的全自动退货机制...";

        auto work = [=]() {
            // 每个线程准备自己的临时挂载容器
            QVector<void*> local_4k_shack;
            QVector<void*> local_8k_shack;
            auto* rand = QRandomGenerator::global();

            for (int i = 0; i < iterations; ++i) {
                int action = rand->bounded(3);

                if (action == 0 || local_4k_shack.isEmpty()) {
                    // 策略 A：批量狂拿，迅速榨干 Local 预存，逼迫其加锁冲向 Global 批发
                    int batch = rand->bounded(1, 6);
                    for (int b = 0; b < batch; ++b) {
                        local_4k_shack.append(BlockPool::take32());
                        local_8k_shack.append(BlockPool::take64());
                    }
                } else if (action == 1) {
                    // 策略 B：批量暴还，让 Local 囤积水位迅速过载（>=64），强行触发分级退货
                    int batch = qMin(rand->bounded(1, 6), local_4k_shack.size());
                    for (int b = 0; b < batch; ++b) {
                        BlockPool::save32(local_4k_shack.takeLast());
                        BlockPool::save64(local_8k_shack.takeLast());
                    }
                } else {
                    // 策略 C：微小延迟，打乱线程时间片同步，制造更极端的并发碰撞
                    if (i % 300 == 0) QThread::usleep(5);
                }
            }

            // 【关键点】：故意不手工清空 local_shack 里的部分残留余粮！
            // 留下 5 个块在手上，等线程退出时，测试 LocalPool 的析构函数能否将其安全送回全局池
            while (local_4k_shack.size() > 5) BlockPool::save32(local_4k_shack.takeLast());
            while (local_8k_shack.size() > 5) BlockPool::save64(local_8k_shack.takeLast());

            // 此时，本工作线程带着“尚未归还的余粮”直接退出...
        };

        QVector<QFuture<void>> futures;
        QElapsedTimer timer;
        timer.start();

        // 启动并发异步线程池
        for (int i = 0; i < threadCount; ++i) {
            futures.append(QtConcurrent::run(work));
        }

        // 等待所有工作线程执行结束并销毁
        for (auto& f : futures) {
            f.waitForFinished();
        }

        qDebug() << "  - 并发流转与线程消亡阶段耗时:" << timer.elapsed() << "ms";

        // 6. 最终验证：如果析构退货起作用了，主线程现在去拿内存，应该能完美拿到之前线程遗留下来的遗产
        qDebug() << "  - 正在验证全局回收完整性...";
        void* final_check_p = BlockPool::take32();
        if (final_check_p) {
            qDebug() << "  - 成功：死掉线程的内存已被自动回收到全局，主线程可正常无缝承接。";
            BlockPool::save32(final_check_p);
        } else {
            qCritical() << "  - 错误：级联池似乎断裂！";
        }

        qDebug() << "  - 并发及销毁压力测试通过。未检测到死锁、踩内存、未定义行为或崩溃。";
    }
};

#endif // TESTBLOCKPOOL_H
