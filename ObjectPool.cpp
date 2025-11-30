#include "ObjectPool.h"
#include <cstdlib>
#include <iostream>

// 构造函数已在头文件中定义

// 析构函数
template <typename T, size_t Alignment>
ObjectPool<T, Alignment>::~ObjectPool() {
    // 释放所有内存块
    for (void* block : blocks_) {
        #ifdef _WIN32
        _aligned_free(block);
        #else
        std::free(block);
        #endif
    }
}

// 分配对象
template <typename T, size_t Alignment>
T* ObjectPool<T, Alignment>::allocate() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (free_list_ == nullptr) {
        allocate_new_block();
    }
    
    // 从空闲链表中取出一个节点
    FreeNode* node = free_list_;
    free_list_ = node->next;
    
    allocated_count_++;
    if (allocated_count_ > peak_allocated_count_) {
        peak_allocated_count_ = allocated_count_;
    }
    
    // 返回对象指针
    return reinterpret_cast<T*>(node);
}

// 释放对象
template <typename T, size_t Alignment>
void ObjectPool<T, Alignment>::deallocate(T* ptr) {
    if (ptr == nullptr) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    // 将对象指针转换为空闲节点
    FreeNode* node = reinterpret_cast<FreeNode*>(ptr);
    
    // 将节点插入空闲链表头部
    node->next = free_list_;
    free_list_ = node;
    
    allocated_count_--;
}

// 统计接口：已分配对象数量
template <typename T, size_t Alignment>
size_t ObjectPool<T, Alignment>::allocated_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return allocated_count_;
}

// 统计接口：峰值内存使用量（字节）
template <typename T, size_t Alignment>
size_t ObjectPool<T, Alignment>::peak_memory() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return peak_allocated_count_ * object_size_;
}

// 分配新的内存块
template <typename T, size_t Alignment>
void ObjectPool<T, Alignment>::allocate_new_block() {
    // 计算内存块的总大小
    size_t total_size = block_size_ * object_size_;
    
    // 分配对齐的内存块
    void* block = nullptr;
    #ifdef _WIN32
    // Windows平台使用_aligned_malloc
    block = _aligned_malloc(total_size, Alignment);
    #else
    // Linux平台使用posix_memalign
    if (posix_memalign(&block, Alignment, total_size) != 0) {
        block = nullptr;
    }
    #endif
    if (block == nullptr) {
        throw std::bad_alloc();
    }
    
    // 将内存块添加到块列表中
    blocks_.push_back(block);
    
    // 将内存块分割为多个对象，并添加到空闲链表中
    char* current = static_cast<char*>(block);
    for (size_t i = 0; i < block_size_; ++i) {
        FreeNode* node = reinterpret_cast<FreeNode*>(current);
        node->next = free_list_;
        free_list_ = node;
        current += object_size_;
    }
}

// 显式实例化常用类型（可选）
template class ObjectPool<int>;
template class ObjectPool<double>;
