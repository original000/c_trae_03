#ifndef LOCK_FREE_QUEUE_H
#define LOCK_FREE_QUEUE_H

#include <atomic>
#include <memory>

// 无锁双端队列实现
template <typename T>
class LockFreeQueue {
private:
    struct Node {
        std::shared_ptr<T> data;
        Node* next;
        Node* prev;

        Node() : next(nullptr), prev(nullptr) {}
        explicit Node(T value) : data(std::make_shared<T>(std::move(value))), next(nullptr), prev(nullptr) {}
    };

    std::atomic<Node*> head;
    std::atomic<Node*> tail;

public:
    LockFreeQueue() : head(new Node()), tail(head.load()) {}

    ~LockFreeQueue() {
        while (Node* old_head = head.load()) {
            head.store(old_head->next);
            delete old_head;
        }
    }

    // 禁止拷贝和移动
    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;
    LockFreeQueue(LockFreeQueue&&) = delete;
    LockFreeQueue& operator=(LockFreeQueue&&) = delete;

    // 从队尾入队
    void push_back(T value) {
        Node* new_node = new Node(std::move(value));
        Node* old_tail;

        while (true) {
            old_tail = tail.load();
            if (old_tail->next != nullptr) {
                // 队列尾已经被其他线程更新，重试
                continue;
            }
            // 尝试将新节点设置为旧尾节点的next
            if (std::atomic_compare_exchange_weak(reinterpret_cast<std::atomic<Node*>*>(&old_tail->next), &new_node->next, new_node)) {
                // 成功将新节点链接到队列，现在更新tail
                tail.compare_exchange_weak(old_tail, new_node);
                new_node->prev = old_tail;
                break;
            }
        }
    }

    // 从队首出队
    bool pop_front(std::shared_ptr<T>& value) {
        Node* old_head;
        Node* new_head;

        while (true) {
            old_head = head.load();
            if (old_head == tail.load()) {
                // 队列为空
                return false;
            }

            new_head = old_head->next;
            if (new_head == nullptr) {
                // 队列中间状态
                continue;
            }

            // 尝试更新head到new_head
            if (head.compare_exchange_weak(old_head, new_head)) {
                value = new_head->data;
                // 断开旧head的链接
                new_head->prev = nullptr;
                delete old_head;
                return true;
            }
        }
    }

    // 从队尾出队（用于任务窃取）
    bool pop_back(std::shared_ptr<T>& value) {
        Node* old_tail;
        Node* new_tail;

        while (true) {
            old_tail = tail.load();
            if (old_tail == head.load()) {
                // 队列为空
                return false;
            }

            new_tail = old_tail->prev;
            if (new_tail == nullptr) {
                // 队列中间状态或只有一个节点
                continue;
            }

            // 尝试更新tail到new_tail
            if (tail.compare_exchange_weak(old_tail, new_tail)) {
                value = old_tail->data;
                // 断开旧tail的链接
                new_tail->next = nullptr;
                delete old_tail;
                return true;
            }
        }
    }

    // 检查队列是否为空
    bool empty() const {
        return head.load() == tail.load();
    }
};

#endif // LOCK_FREE_QUEUE_H
