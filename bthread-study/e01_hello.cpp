#include <bthread/bthread.h>

#include <cstdio>
#include <cstdint>
#include <unistd.h>

#if defined(__linux__)
#include <sys/syscall.h>
#elif defined(__APPLE__)
#include <pthread.h>
#endif

uint64_t get_thread_id() {
#if defined(__linux__)
    return static_cast<uint64_t>(syscall(SYS_gettid));
#elif defined(__APPLE__)
    uint64_t tid = 0;
    pthread_threadid_np(nullptr, &tid);
    return tid;
#endif
}

void print_info(const char* name) {
    printf(
        "[%s] PID=%ld, TID=%llu, BthreadID=%llu\n",
        name,
        static_cast<long>(getpid()),
        static_cast<unsigned long long>(get_thread_id()),
        static_cast<unsigned long long>(bthread_self())
    );
}

void* task(void*) {
    print_info("Task Start");

    bthread_usleep(1000000);

    print_info("Task End");

    return nullptr;
}

int main() {
    print_info("Main Start");

    bthread_t tid;

    int rc = bthread_start_background(
        &tid,
        nullptr,
        task,
        nullptr
    );

    if (rc != 0) {
        fprintf(stderr, "Create failed: %d\n", rc);
        return 1;
    }

    printf(
        "Main: created bthread %llu\n",
        static_cast<unsigned long long>(tid)
    );

    bthread_join(tid, nullptr);

    print_info("Main End");

    return 0;
}
