#include "Coroutine.h"
#include <iostream>

CoroutineScheduler::CoroutineScheduler()
    : next_coroutine_id_(1), current_coroutine_id_(0), main_fiber_(nullptr) {
    main_fiber_ = ConvertThreadToFiber(nullptr);
    if (!main_fiber_) {
        std::cerr << "Failed to convert thread to fiber, error code: " << GetLastError() << std::endl;
    }
}

CoroutineScheduler::~CoroutineScheduler() {
    for (auto& pair : coroutines_) {
        if (pair.second->fiber) {
            DeleteFiber(pair.second->fiber);
        }
        delete pair.second;
    }
    ConvertFiberToThread();
}

CoroutineScheduler::CoroutineID CoroutineScheduler::create_coroutine(CoroutineFunc func) {
    CoroutineID id = next_coroutine_id_++;
    Coroutine* coro = new Coroutine(id, std::move(func));
    coroutines_[id] = coro;
    ready_queue_.push(id);
    return id;
}

void CoroutineScheduler::yield() {
    if (current_coroutine_id_ == 0) {
        return; // main fiber cannot yield
    }

    Coroutine* current_coro = coroutines_[current_coroutine_id_];
    current_coro->status = CoroutineStatus::READY;
    ready_queue_.push(current_coroutine_id_);

    CoroutineID next_id = ready_queue_.front();
    ready_queue_.pop();
    Coroutine* next_coro = coroutines_[next_id];

    current_coroutine_id_ = next_id;
    next_coro->status = CoroutineStatus::RUNNING;

    SwitchToFiber(next_coro->fiber ? next_coro->fiber : main_fiber_);
}

void CoroutineScheduler::resume(CoroutineID id) {
    auto it = coroutines_.find(id);
    if (it == coroutines_.end() || it->second->status == CoroutineStatus::DEAD) {
        return;
    }

    Coroutine* coro = it->second;
    if (current_coroutine_id_ != 0) {
        Coroutine* current_coro = coroutines_[current_coroutine_id_];
        current_coro->status = CoroutineStatus::READY;
        ready_queue_.push(current_coroutine_id_);
    }

    current_coroutine_id_ = id;
    coro->status = CoroutineStatus::RUNNING;

    if (!coro->fiber) {
        coro->fiber = CreateFiberEx(sizeof(coro->stack), 0, FIBER_FLAG_FLOAT_SWITCH, fiber_entry, this);
        if (!coro->fiber) {
            std::cerr << "Failed to create fiber for coroutine " << id << ", error code: " << GetLastError() << std::endl;
            return;
        }
    }

    SwitchToFiber(coro->fiber);
}

CoroutineStatus CoroutineScheduler::get_status(CoroutineID id) const {
    auto it = coroutines_.find(id);
    if (it == coroutines_.end()) {
        return CoroutineStatus::DEAD;
    }
    return it->second->status;
}

void CoroutineScheduler::run() {
    while (!ready_queue_.empty()) {
        CoroutineID id = ready_queue_.front();
        ready_queue_.pop();
        resume(id);
    }
}

void __stdcall CoroutineScheduler::fiber_entry(LPVOID param) {
    CoroutineScheduler* scheduler = static_cast<CoroutineScheduler*>(param);
    CoroutineID current_id = scheduler->current_coroutine_id_;
    auto it = scheduler->coroutines_.find(current_id);
    if (it == scheduler->coroutines_.end()) {
        scheduler->current_coroutine_id_ = 0;
        SwitchToFiber(scheduler->main_fiber_);
        return;
    }
    Coroutine* current_coro = it->second;

    try {
        current_coro->func();
    } catch (const std::exception& e) {
        std::cerr << "Coroutine " << current_coro->id << " threw exception: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Coroutine " << current_coro->id << " threw unknown exception" << std::endl;
    }

    current_coro->status = CoroutineStatus::DEAD;
    scheduler->current_coroutine_id_ = 0;
    SwitchToFiber(scheduler->main_fiber_);
}
