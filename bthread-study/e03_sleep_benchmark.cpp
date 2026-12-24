#include <bthread/bthread.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

constexpr int WORKERS = 8;
constexpr int TASKS = 160;
constexpr int SLEEP_MS = 100;

struct TaskArgs {
    bool bthread_sleep;
};

void* task(void* arg) {
    auto* args = static_cast<TaskArgs*>(arg);

    if (args->bthread_sleep) {
        // 挂起 bthread，释放 worker
        bthread_usleep(SLEEP_MS * 1000);
    } else {
        // 阻塞 pthread worker
        std::this_thread::sleep_for(
            std::chrono::milliseconds(SLEEP_MS)
        );
    }

    return nullptr;
}

void* warmup(void*) {
    return nullptr;
}

int main(int argc, char** argv) {
    if (argc != 2 ||
        (strcmp(argv[1], "A") != 0 &&
         strcmp(argv[1], "B") != 0)) {

        fprintf(stderr, "Usage: %s A|B\n", argv[0]);

        return 1;
    }

    TaskArgs args{
        strcmp(argv[1], "B") == 0
    };

    int rc = bthread_setconcurrency(WORKERS);

    if (rc != 0) {
        fprintf(stderr, "Set concurrency failed: %d\n", rc);
        return 1;
    }

    // 预热：提前初始化 bthread 调度器
    bthread_t warmup_tid;

    rc = bthread_start_background(
        &warmup_tid,
        nullptr,
        warmup,
        nullptr
    );

    if (rc != 0) {
        return 1;
    }

    bthread_join(warmup_tid, nullptr);

    std::vector<bthread_t> tids;
    tids.reserve(TASKS);

    auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < TASKS; ++i) {
        bthread_t tid;

        rc = bthread_start_background(
            &tid,
            nullptr,
            task,
            &args
        );

        if (rc != 0) {
            fprintf(stderr, "Create failed: %d\n", rc);

            for (auto id : tids) {
                bthread_join(id, nullptr);
            }

            return 1;
        }

        tids.push_back(tid);
    }

    for (auto tid : tids) {
        bthread_join(tid, nullptr);
    }

    auto end = std::chrono::steady_clock::now();

    double elapsed_ms =
        std::chrono::duration<double, std::milli>(
            end - start
        ).count();

    double throughput =
        TASKS * 1000.0 / elapsed_ms;

    printf(
        "mode=%s workers=%d tasks=%d "
        "elapsed_ms=%.3f tasks_per_sec=%.3f\n",
        argv[1],
        bthread_getconcurrency(),
        TASKS,
        elapsed_ms,
        throughput
    );

    return 0;
}
