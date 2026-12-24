#include <bthread/bthread.h>

#include <cstdio>
#include <cstdint>
#include <vector>
#include <unistd.h>

#if defined(__linux__)
#include <sys/syscall.h>
#elif defined(__APPLE__)
#include <pthread.h>
#endif

constexpr int WORKERS = 8;
constexpr int TASKS = 160;
constexpr int ROUNDS = 20;

uint64_t get_thread_id() {
#if defined(__linux__)
    return static_cast<uint64_t>(syscall(SYS_gettid));
#elif defined(__APPLE__)
    uint64_t tid = 0;
    pthread_threadid_np(nullptr, &tid);
    return tid;
#endif
}

struct Result {
    int migrations = 0;
};

void* task(void* arg) {
    auto* result = static_cast<Result*>(arg);

    for (int i = 0; i < ROUNDS; ++i) {
        uint64_t before = get_thread_id();

        bthread_usleep(1000);

        uint64_t after = get_thread_id();

        if (before != after) {
            ++result->migrations;
        }
    }

    return nullptr;
}

int main() {
    int rc = bthread_setconcurrency(WORKERS);

    if (rc != 0) {
        fprintf(stderr, "Set concurrency failed: %d\n", rc);
        return 1;
    }

    std::vector<Result> results(TASKS);
    std::vector<bthread_t> tids;

    tids.reserve(TASKS);

    for (int i = 0; i < TASKS; ++i) {
        bthread_t tid;

        rc = bthread_start_background(
            &tid,
            nullptr,
            task,
            &results[i]
        );

        if (rc != 0) {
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

    int total_migrations = 0;
    int migrated_tasks = 0;

    for (const auto& result : results) {
        total_migrations += result.migrations;

        if (result.migrations > 0) {
            ++migrated_tasks;
        }
    }

    int observations = TASKS * ROUNDS;

    printf("Workers               = %d\n", WORKERS);
    printf("Bthreads              = %d\n", TASKS);
    printf("Sleep observations    = %d\n", observations);
    printf("Migration count       = %d\n", total_migrations);
    printf("Migration rate        = %.2f%%\n",
           total_migrations * 100.0 / observations);
    printf("Migrated bthreads     = %d\n", migrated_tasks);
    printf("Migrated bthread rate = %.2f%%\n",
           migrated_tasks * 100.0 / TASKS);

    return 0;
}
