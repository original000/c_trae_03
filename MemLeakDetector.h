#ifndef MEM_LEAK_DETECTOR_H
#define MEM_LEAK_DETECTOR_H

#include "StackTraceWin.h"
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <fstream>
#include <mutex>
#include <iostream>

class MemLeakDetector
{
public:
    static MemLeakDetector& instance()
    {
        static MemLeakDetector inst;
        return inst;
    }

    void registerAllocation(void* ptr, size_t size, const StackTrace& stack)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        if (m_allocatedMemory.find(ptr) != m_allocatedMemory.end())
        {
            std::cerr << "ERROR: Double allocation detected at pointer 0x" 
                      << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
            return;
        }
        
        m_allocatedMemory[ptr] = { size, stack };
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
        std::unordered_map<StackTrace, size_t> leakByStack;
        
        for (const auto& pair : m_allocatedMemory)
        {
            totalLeaked += pair.second.size;
            leakByStack[pair.second.stack] += pair.second.size;
        }
        
        // 输出报告
        outFile << "Memory Leak Report" << std::endl;
        outFile << "==================" << std::endl;
        outFile << "Total leaked memory: " << totalLeaked << " bytes" << std::endl;
        outFile << "Number of leaked blocks: " << m_allocatedMemory.size() << std::endl;
        outFile << std::endl;
        outFile << "Leak hotspots (by call stack):" << std::endl;
        outFile << "=============================" << std::endl;
        
        for (const auto& pair : leakByStack)
        {
            outFile << "Leaked: " << pair.second << " bytes" << std::endl;
            outFile << "Call stack: " << pair.first.toString() << std::endl;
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

    struct AllocationInfo
    {
        size_t size;
        StackTrace stack;
    };

    std::unordered_map<void*, AllocationInfo> m_allocatedMemory;
    std::unordered_set<void*> m_deallocatedMemory;
    size_t m_totalAllocated = 0;
    mutable std::mutex m_mutex;
};

// 重载全局new/delete
extern "C++"
{
    void* operator new(size_t size)
    {
        void* ptr = malloc(size);
        if (ptr == nullptr)
        {
            throw std::bad_alloc();
        }
        MemLeakDetector::instance().registerAllocation(ptr, size, StackTrace());
        return ptr;
    }

    void operator delete(void* ptr) noexcept
    {
        if (ptr != nullptr)
        {
            MemLeakDetector::instance().registerDeallocation(ptr);
            free(ptr);
        }
    }

    void* operator new[](size_t size)
    {
        void* ptr = malloc(size);
        if (ptr == nullptr)
        {
            throw std::bad_alloc();
        }
        MemLeakDetector::instance().registerAllocation(ptr, size, StackTrace());
        return ptr;
    }

    void operator delete[](void* ptr) noexcept
    {
        if (ptr != nullptr)
        {
            MemLeakDetector::instance().registerDeallocation(ptr);
            free(ptr);
        }
    }
}

#endif // MEM_LEAK_DETECTOR_H
