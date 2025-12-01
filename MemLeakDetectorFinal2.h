#ifndef MEM_LEAK_DETECTOR_FINAL2_H
#define MEM_LEAK_DETECTOR_FINAL2_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <fstream>
#include <mutex>
#include <iostream>
#include <cstdlib>

// 内存分配信息
struct AllocationInfo
{
    size_t size;
    const char* file;
    int line;
};

class MemLeakDetector
{
public:
    static MemLeakDetector& instance()
    {
        static MemLeakDetector inst;
        return inst;
    }

    void registerAllocation(void* ptr, size_t size, const char* file, int line)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        if (m_allocatedMemory.find(ptr) != m_allocatedMemory.end())
        {
            std::cerr << "ERROR: Double allocation detected at pointer 0x" 
                      << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec 
                      << " in file " << file << " at line " << line << std::endl;
            return;
        }
        
        m_allocatedMemory[ptr] = { size, file, line };
        m_totalAllocated += size;
    }

    void registerDeallocation(void* ptr)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        auto it = m_allocatedMemory.find(ptr);
        if (it != m_allocatedMemory.end())
        {
            m_totalAllocated -= it->second.size;
            m_allocatedMemory.erase(it);
        }
        else if (m_deallocatedMemory.find(ptr) != m_deallocatedMemory.end())
        {
            std::cerr << "ERROR: Double delete detected at pointer 0x" 
                      << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
        }
        else
        {
            std::cerr << "ERROR: Delete of unknown pointer 0x" 
                      << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
        }
        
        m_deallocatedMemory.insert(ptr);
    }

    void generateReport() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        std::ofstream outFile("leak_report.txt");
        if (!outFile.is_open())
        {
            std::cerr << "ERROR: Failed to open leak_report.txt for writing" << std::endl;
            return;
        }
        
        // 计算泄漏总量
        size_t totalLeaked = 0;
        
        for (const auto& pair : m_allocatedMemory)
        {
            totalLeaked += pair.second.size;
        }
        
        // 输出报告
        outFile << "Memory Leak Report" << std::endl;
        outFile << "==================" << std::endl;
        outFile << "Total leaked memory: " << totalLeaked << " bytes" << std::endl;
        outFile << "Number of leaked blocks: " << m_allocatedMemory.size() << std::endl;
        outFile << std::endl;
        outFile << "Leaked blocks:" << std::endl;
        outFile << "==============" << std::endl;
        
        for (const auto& pair : m_allocatedMemory)
        {
            outFile << "Pointer: 0x" << std::hex << reinterpret_cast<uintptr_t>(pair.first) << std::dec << std::endl;
            outFile << "Size: " << pair.second.size << " bytes" << std::endl;
            outFile << "Location: " << pair.second.file << ":" << pair.second.line << std::endl;
            outFile << std::endl;
        }
        
        outFile.close();
        std::cout << "Leak report generated: leak_report.txt" << std::endl;
    }

    ~MemLeakDetector()
    {
        generateReport();
    }

private:
    MemLeakDetector() = default;
    MemLeakDetector(const MemLeakDetector&) = delete;
    MemLeakDetector& operator=(const MemLeakDetector&) = delete;

    std::unordered_map<void*, AllocationInfo> m_allocatedMemory;
    std::unordered_set<void*> m_deallocatedMemory;
    size_t m_totalAllocated = 0;
    mutable std::mutex m_mutex;
};

// 自定义内存分配函数
template<typename T, typename... Args>
T* trackedNew(const char* file, int line, Args&&... args)
{
    size_t size = sizeof(T);
    void* ptr = std::malloc(size);
    if (ptr == nullptr)
    {
        throw std::bad_alloc();
    }
    
    // 构造对象
    T* obj = new (ptr) T(std::forward<Args>(args)...);
    
    // 注册分配
    MemLeakDetector::instance().registerAllocation(obj, size, file, line);
    
    return obj;
}

// 自定义数组分配函数
template<typename T>
T* trackedNewArray(const char* file, int line, size_t count)
{
    size_t size = sizeof(T) * count;
    void* ptr = std::malloc(size);
    if (ptr == nullptr)
    {
        throw std::bad_alloc();
    }
    
    // 构造对象
    T* obj = new (ptr) T[count];
    
    // 注册分配
    MemLeakDetector::instance().registerAllocation(obj, size, file, line);
    
    return obj;
}

// 自定义内存释放函数
template<typename T>
void trackedDelete(T* ptr)
{
    if (ptr == nullptr)
    {
        return;
    }
    
    // 注册释放
    MemLeakDetector::instance().registerDeallocation(ptr);
    
    // 析构对象
    ptr->~T();
    
    // 释放内存
    std::free(ptr);
}

// 自定义数组释放函数
template<typename T>
void trackedDeleteArray(T* ptr)
{
    if (ptr == nullptr)
    {
        return;
    }
    
    // 注册释放
    MemLeakDetector::instance().registerDeallocation(ptr);
    
    // 析构对象
    for (size_t i = 0; i < sizeof(*ptr); ++i)
    {
        ptr[i].~T();
    }
    
    // 释放内存
    std::free(ptr);
}

#endif // MEM_LEAK_DETECTOR_FINAL2_H
