#ifndef MEM_LEAK_DETECTOR_FIXED_H
#define MEM_LEAK_DETECTOR_FIXED_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <fstream>
#include <mutex>
#include <iostream>
#include <cstdlib>

// 前置声明
class MemLeakDetector;

// 全局变量，用于在程序结束时自动调用报告生成
static MemLeakDetector* g_leakDetector = nullptr;

class MemLeakDetector
{
public:
    static MemLeakDetector& instance()
    {
        if (g_leakDetector == nullptr)
        {
            g_leakDetector = new MemLeakDetector();
        }
        return *g_leakDetector;
    }

    void registerAllocation(void* ptr, size_t size)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        if (m_allocatedMemory.find(ptr) != m_allocatedMemory.end())
        {
            std::cerr << "ERROR: Double allocation detected at pointer 0x" 
                      << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
            return;
        }
        
        m_allocatedMemory[ptr] = size;
        m_totalAllocated += size;
    }

    void registerDeallocation(void* ptr)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        auto it = m_allocatedMemory.find(ptr);
        if (it != m_allocatedMemory.end())
        {
            m_totalAllocated -= it->second;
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
            totalLeaked += pair.second;
        }
        
        // 输出报告
        outFile << "Memory Leak Report" << std::endl;
        outFile << "==================" << std::endl;
        outFile << "Total leaked memory: " << totalLeaked << " bytes" << std::endl;
        outFile << "Number of leaked blocks: " << m_allocatedMemory.size() << std::endl;
        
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

    std::unordered_map<void*, size_t> m_allocatedMemory;
    std::unordered_set<void*> m_deallocatedMemory;
    size_t m_totalAllocated = 0;
    mutable std::mutex m_mutex;
};

// 重载全局new/delete
extern "C++"
{
    void* operator new(size_t size)
    {
        void* ptr = std::malloc(size);
        if (ptr == nullptr)
        {
            throw std::bad_alloc();
        }
        MemLeakDetector::instance().registerAllocation(ptr, size);
        return ptr;
    }

    void operator delete(void* ptr) noexcept
    {
        if (ptr != nullptr)
        {
            MemLeakDetector::instance().registerDeallocation(ptr);
            std::free(ptr);
        }
    }

    void* operator new[](size_t size)
    {
        void* ptr = std::malloc(size);
        if (ptr == nullptr)
        {
            throw std::bad_alloc();
        }
        MemLeakDetector::instance().registerAllocation(ptr, size);
        return ptr;
    }

    void operator delete[](void* ptr) noexcept
    {
        if (ptr != nullptr)
        {
            MemLeakDetector::instance().registerDeallocation(ptr);
            std::free(ptr);
        }
    }
}

// 全局函数，用于在程序结束时销毁检测器
void __attribute__((destructor)) destroyLeakDetector()
{
    if (g_leakDetector != nullptr)
    {
        delete g_leakDetector;
        g_leakDetector = nullptr;
    }
}

#endif // MEM_LEAK_DETECTOR_FIXED_H
