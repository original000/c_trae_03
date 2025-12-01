#ifndef MEM_LEAK_DETECTOR_FINAL_H
#define MEM_LEAK_DETECTOR_FINAL_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <fstream>
#include <mutex>
#include <iostream>
#include <cstdlib>

// 宏定义，用于替换new和delete
#define new new(__FILE__, __LINE__)
#define delete delete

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

// 自定义new运算符
extern "C++"
{
    void* operator new(size_t size, const char* file, int line)
    {
        void* ptr = std::malloc(size);
        if (ptr == nullptr)
        {
            throw std::bad_alloc();
        }
        MemLeakDetector::instance().registerAllocation(ptr, size, file, line);
        return ptr;
    }

    void* operator new[](size_t size, const char* file, int line)
    {
        void* ptr = std::malloc(size);
        if (ptr == nullptr)
        {
            throw std::bad_alloc();
        }
        MemLeakDetector::instance().registerAllocation(ptr, size, file, line);
        return ptr;
    }

    // 确保delete可以正确处理带文件和行号的new
    void operator delete(void* ptr, const char* file, int line) noexcept
    {
        if (ptr != nullptr)
        {
            MemLeakDetector::instance().registerDeallocation(ptr);
            std::free(ptr);
        }
    }

    void operator delete[](void* ptr, const char* file, int line) noexcept
    {
        if (ptr != nullptr)
        {
            MemLeakDetector::instance().registerDeallocation(ptr);
            std::free(ptr);
        }
    }
}

#endif // MEM_LEAK_DETECTOR_FINAL_H
