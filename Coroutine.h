#ifndef COROUTINE_H
#define COROUTINE_H

#include <Windows.h>
#include <functional>
#include <unordered_map>
#include <queue>
#include <stdint.h>

enum class CoroutineStatus {
    READY,
    RUNNING,
    DEAD
};

class CoroutineScheduler {
public:
    using CoroutineFunc = std::function<void()>;
    using CoroutineID = uint64_t;

    CoroutineScheduler();
    ~CoroutineScheduler();

    CoroutineID create_coroutine(CoroutineFunc func);
    void yield();
    void resume(CoroutineID id);
    CoroutineStatus get_status(CoroutineID id) const;

    void run();

private:
    struct Coroutine {
        CoroutineID id;
        CoroutineFunc func;
        CoroutineStatus status;
        LPVOID fiber;
        char stack[64 * 1024]; // 64KB stack

        Coroutine(CoroutineID id, CoroutineFunc func)
            : id(id), func(std::move(func)), status(CoroutineStatus::READY), fiber(nullptr) {}
    };

    CoroutineID next_coroutine_id_;
    std::unordered_map<CoroutineID, Coroutine*> coroutines_;
    std::queue<CoroutineID> ready_queue_;
    CoroutineID current_coroutine_id_;
    LPVOID main_fiber_;

    static void __stdcall fiber_entry(LPVOID param);
    void resume_coroutine(Coroutine* coro);
};

#endif // COROUTINE_H