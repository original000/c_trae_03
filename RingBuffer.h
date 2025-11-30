#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <atomic>
#include <vector>
#include <chrono>
#include <thread>
#include <cstddef>
#include <cassert>
#include <type_traits>

/**
 * 工业级无锁环形缓冲区
 * 支持 SPSC (单生产者单消费者) 和 MPSC (多生产者单消费者) 模式
 * 容量必须是 2 的幂，支持任意类型 T
 */
template <typename T>
class RingBuffer {
public:
    /**
     * 构造函数
     * @param capacity 缓冲区容量，必须是 2 的幂
     * @param mpsc 是否启用 MPSC 模式
     */
    explicit RingBuffer(size_t capacity, bool mpsc = false);

    /**
     * 析构函数
     */
    ~RingBuffer();

    /**
     * 尝试推送一个元素到缓冲区
     * @param value 要推送的元素
     * @return 成功返回 true，失败返回 false
     */
    bool try_push(const T& value);

    /**
     * 尝试推送一个元素到缓冲区（移动版本）
     * @param value 要推送的元素
     * @return 成功返回 true，失败返回 false
     */
    bool try_push(T&& value);

    /**
     * 尝试从缓冲区弹出一个元素
     * @param value 用于存储弹出元素的引用
     * @return 成功返回 true，失败返回 false
     */
    bool try_pop(T& value);

    /**
     * 在缓冲区中构造一个元素
     * @param args 构造元素所需的参数
     * @return 成功返回 true，失败返回 false
     */
    template <typename... Args>
    bool emplace(Args&&... args);

    /**
     * 等待从缓冲区弹出一个元素（带超时）
     * @param value 用于存储弹出元素的引用
     * @param timeout 超时时间
     * @return 成功返回 true，超时返回 false
     */
    template <typename Rep, typename Period>
    bool wait_pop(T& value, const std::chrono::duration<Rep, Period>& timeout);

    /**
     * 获取缓冲区中的元素数量
     * @return 元素数量
     */
    size_t size() const;

    /**
     * 检查缓冲区是否为空
     * @return 空返回 true，否则返回 false
     */
    bool empty() const;

    /**
     * 检查缓冲区是否已满
     * @return 满返回 true，否则返回 false
     */
    bool full() const;

    /**
     * 获取缓冲区的容量
     * @return 容量
     */
    size_t capacity() const;

private:
    /**
     * 计算下一个索引位置
     * @param idx 当前索引
     * @return 下一个索引
     */
    size_t next_index(size_t idx) const;

    /**
     * 自旋锁（用于 MPSC 模式）
     */
    class SpinLock {
    public:
        SpinLock() : locked_(false) {}

        void lock() {
            while (locked_.exchange(true, std::memory_order_acquire)) {
                // 自旋等待
            }
        }

        void unlock() {
            locked_.store(false, std::memory_order_release);
        }

    private:
        std::atomic<bool> locked_;
    };

private:
    const size_t capacity_;       // 缓冲区容量
    const size_t mask_;           // 索引掩码，用于快速计算下一个索引
    const bool mpsc_;             // 是否启用 MPSC 模式

    std::vector<T> buffer_;       // 实际存储元素的缓冲区

    std::atomic<size_t> head_;    // 消费者索引
    std::atomic<size_t> tail_;    // 生产者索引

    SpinLock spin_lock_;          // MPSC 模式下的自旋锁
};

#include "RingBuffer.inl"

#endif // RING_BUFFER_H
