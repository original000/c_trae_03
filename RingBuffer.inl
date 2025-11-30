#ifndef RING_BUFFER_INL
#define RING_BUFFER_INL

#include "RingBuffer.h"

/**
 * 构造函数实现
 */
template <typename T>
RingBuffer<T>::RingBuffer(size_t capacity, bool mpsc)
    : capacity_(capacity)
    , mask_(capacity - 1)
    , mpsc_(mpsc)
    , buffer_(capacity)
    , head_(0)
    , tail_(0)
{
    // 确保容量是 2 的幂
    assert((capacity & (capacity - 1)) == 0 && "Capacity must be a power of two");
    assert(capacity > 0 && "Capacity must be greater than zero");
}

/**
 * 析构函数实现
 */
template <typename T>
RingBuffer<T>::~RingBuffer() {
    // 确保缓冲区为空
    if (!empty()) {
        size_t head = head_.load(std::memory_order_relaxed);
        size_t tail = tail_.load(std::memory_order_relaxed);
        while (head != tail) {
            buffer_[head & mask_].~T();
            head = next_index(head);
        }
    }
}

/**
 * 尝试推送一个元素到缓冲区（const& 版本）
 */
template <typename T>
bool RingBuffer<T>::try_push(const T& value) {
    return emplace(value);
}

/**
 * 尝试推送一个元素到缓冲区（&& 版本）
 */
template <typename T>
bool RingBuffer<T>::try_push(T&& value) {
    return emplace(std::move(value));
}

/**
 * 尝试从缓冲区弹出一个元素
 */
template <typename T>
bool RingBuffer<T>::try_pop(T& value) {
    size_t head = head_.load(std::memory_order_relaxed);
    size_t tail = tail_.load(std::memory_order_acquire);

    if (head == tail) {
        return false; // 缓冲区为空
    }

    // 读取元素
    value = std::move(buffer_[head & mask_]);
    buffer_[head & mask_].~T();

    // 更新 head
    if (!mpsc_) {
        // SPSC 模式
        head_.store(next_index(head), std::memory_order_release);
    } else {
        // MPSC 模式下消费者也是单线程，所以可以直接更新
        head_.store(next_index(head), std::memory_order_release);
    }

    return true;
}

/**
 * 在缓冲区中构造一个元素
 */
template <typename T>
template <typename... Args>
bool RingBuffer<T>::emplace(Args&&... args) {
    if (mpsc_) {
        // MPSC 模式：使用自旋锁保护整个 push 操作
        spin_lock_.lock();
        size_t head = head_.load(std::memory_order_acquire);
        size_t tail = tail_.load(std::memory_order_relaxed);
        size_t next_tail = next_index(tail);

        if (next_tail - head > capacity_) {
            spin_lock_.unlock();
            return false; // 缓冲区已满
        }

        // 构造元素
        new (&buffer_[tail & mask_]) T(std::forward<Args>(args)...);

        // 更新 tail
        tail_.store(next_tail, std::memory_order_release);
        spin_lock_.unlock();
        return true;
    } else {
        // SPSC 模式：无锁实现
        size_t tail = tail_.load(std::memory_order_relaxed);
        size_t next_tail = next_index(tail);
        size_t head = head_.load(std::memory_order_acquire);

        if (next_tail - head > capacity_) {
            return false; // 缓冲区已满
        }

        // 构造元素
        new (&buffer_[tail & mask_]) T(std::forward<Args>(args)...);

        // 更新 tail
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }
}

/**
 * 等待从缓冲区弹出一个元素（带超时）
 */
template <typename T>
template <typename Rep, typename Period>
bool RingBuffer<T>::wait_pop(T& value, const std::chrono::duration<Rep, Period>& timeout) {
    auto start = std::chrono::steady_clock::now();

    while (true) {
        if (try_pop(value)) {
            return true;
        }

        auto now = std::chrono::steady_clock::now();
        if (now - start >= timeout) {
            return false;
        }

        // 短暂休眠，避免忙等待
        std::this_thread::yield();
    }
}

/**
 * 获取缓冲区中的元素数量
 */
template <typename T>
size_t RingBuffer<T>::size() const {
    size_t head = head_.load(std::memory_order_acquire);
    size_t tail = tail_.load(std::memory_order_acquire);
    return tail - head;
}

/**
 * 检查缓冲区是否为空
 */
template <typename T>
bool RingBuffer<T>::empty() const {
    return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
}

/**
 * 检查缓冲区是否已满
 */
template <typename T>
bool RingBuffer<T>::full() const {
    size_t tail = tail_.load(std::memory_order_relaxed);
    size_t next_tail = next_index(tail);
    return next_tail == head_.load(std::memory_order_acquire);
}

/**
 * 获取缓冲区的容量
 */
template <typename T>
size_t RingBuffer<T>::capacity() const {
    return capacity_;
}

/**
 * 计算下一个索引位置
 */
template <typename T>
size_t RingBuffer<T>::next_index(size_t idx) const {
    return idx + 1;
}

#endif // RING_BUFFER_INL
