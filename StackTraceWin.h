#ifndef STACK_TRACE_WIN_H
#define STACK_TRACE_WIN_H

#include <windows.h>
#include <dbghelp.h>
#include <vector>
#include <string>
#include <sstream>

#pragma comment(lib, "dbghelp.lib")

class StackTrace
{
public:
    StackTrace()
    {
        // 暂时禁用调用栈捕获，避免程序卡住
        m_frames.push_back(0);
    }

    std::string toString() const
    {
        std::ostringstream oss;
        for (uintptr_t frame : m_frames)
        {
            oss << "0x" << std::hex << frame << " ";
        }
        return oss.str();
    }

    bool operator==(const StackTrace& other) const
    {
        return m_frames == other.m_frames;
    }

    size_t hash() const
    {
        size_t h = 0;
        for (uintptr_t frame : m_frames)
        {
            h ^= std::hash<uintptr_t>()(frame) + 0x9e3779b9 + (h << 6) + (h >> 2);
        }
        return h;
    }

private:
    std::vector<uintptr_t> m_frames;
};

namespace std
{
    template<> struct hash<StackTrace>
    {
        size_t operator()(const StackTrace& st) const
        {
            return st.hash();
        }
    };
}

#endif // STACK_TRACE_WIN_H
