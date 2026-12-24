#include <bthread/bthread.h>
#include <bthread/countdown_event.h>

#include <cstdio>
#include <vector>
#include <unistd.h>

constexpr int WORKERS = 8;
constexpr int TASKS = 2000;

struct Context {
    bthread::CountdownEvent ready{TASKS};
    bthread::CountdownEvent finish{1};
};

void* task(void* arg) {
    auto* ctx = static_cast<Context*>(arg);

    // 通知主线程：当前任务已经开始执行
    ctx->ready.signal();

    // 所有 bthread 在这里等待
    ctx->finish.wait();

    return nullptr;
}

int main() {
    int rc = bthread_setconcurrency(WORKERS);

    if (rc != 0) {
        fprintf(stderr, "Set concurrency failed: %d\n", rc);
        return 1;
    }

    Context ctx;

    std::vector<bthread_t> tids;
    tids.reserve(TASKS);

    for (int i = 0; i < TASKS; ++i) {
        bthread_t tid;

        rc = bthread_start_background(
            &tid,
            nullptr,
            task,
            &ctx
        );

        if (rc != 0) {
            fprintf(stderr, "Create failed: %d\n", rc);

            ctx.finish.signal();

            for (auto id : tids) {
                bthread_join(id, nullptr);
            }

            return 1;
        }

        tids.push_back(tid);
    }

    // 等待全部 2000 个 bthread 开始执行
    ctx.ready.wait();

    printf("PID                 = %ld\n",
           static_cast<long>(getpid()));

    printf("Worker concurrency  = %d\n",
           bthread_getconcurrency());

    printf("Created bthreads    = %zu\n",
           tids.size());

    printf("Live task bthreads  = %zu\n",
           tids.size());

    printf("Observe threads now (10 seconds)...\n");

    fflush(stdout);

    // 保持进程存活，方便观察系统线程数量
    sleep(10);

    // 唤醒所有等待中的 bthread
    ctx.finish.signal();

    for (auto tid : tids) {
        bthread_join(tid, nullptr);
    }

    printf("All bthreads finished\n");

    return 0;
}
