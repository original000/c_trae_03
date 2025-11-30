#ifndef OBJECTPOOL_H
#define OBJECTPOOL_H

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

// 通用对象池类
template <typename T, size_t Alignment = alignof(T)>
class ObjectPool {
public:
    // 构造函数，指定每个内存块的大小
    explicit ObjectPool(size_t block_size = 1024) : block_size_(block_size == 0 ? 1024 : block_size),
                                                    object_size_(calculate_block_size()),
                                                    free_list_(nullptr),
                                                    allocated_count_(0),
                                                    peak_allocated_count_(0) {}
    
    // 禁止拷贝和移动
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;
    ObjectPool(ObjectPool&&) = delete;
    ObjectPool& operator=(ObjectPool&&) = delete;
    
    // 析构函数
    ~ObjectPool();
    
    // 分配对象
    T* allocate();
    
    // 释放对象
    void deallocate(T* ptr);
    
    // 统计接口：已分配对象数量
    size_t allocated_count() const;
    
    // 统计接口：峰值内存使用量（字节）
    size_t peak_memory() const;
    
private:
    // 空闲块节点
    struct FreeNode {
        FreeNode* next;
    };
    
    // 计算对齐后的块大小
    static constexpr size_t calculate_block_size() {
        size_t size = sizeof(T);
        if (size < sizeof(FreeNode)) {
            size = sizeof(FreeNode);
        }
        // 对齐到指定的对齐值
        return (size + Alignment - 1) & ~(Alignment - 1);
    }
    
    // 分配新的内存块
    void allocate_new_block();
    
    const size_t block_size_; // 每个内存块中的对象数量
    const size_t object_size_; // 单个对象的对齐后大小
    
    FreeNode* free_list_; // 空闲块链表
    std::vector<void*> blocks_; // 所有分配的内存块
    
    mutable std::mutex mutex_; // 互斥锁，保证线程安全
    size_t allocated_count_; // 当前已分配对象数量
    size_t peak_allocated_count_; // 峰值已分配对象数量
};

#include "ObjectPool.cpp" // 模板类实现放在头文件中

#endif // OBJECTPOOL_H
