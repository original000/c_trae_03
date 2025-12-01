#ifndef STACKWALKER_H
#define STACKWALKER_H

#include <windows.h>
#include <dbghelp.h>
#include <vector>
#include <string>

#pragma comment(lib, "dbghelp.lib")

class StackWalker {
public:
    static std::vector<uintptr_t> GetCurrentStack() {
        std::vector<uintptr_t> stack;
        CONTEXT context;
        RtlCaptureContext(&context);

        STACKFRAME64 stackFrame;
        ZeroMemory(&stackFrame, sizeof(stackFrame));

        #ifdef _M_IX86
        stackFrame.AddrPC.Offset = context.Eip;
        stackFrame.AddrPC.Mode = AddrModeFlat;
        stackFrame.AddrStack.Offset = context.Esp;
        stackFrame.AddrStack.Mode = AddrModeFlat;
        stackFrame.AddrFrame.Offset = context.Ebp;
        stackFrame.AddrFrame.Mode = AddrModeFlat;
        #elif _M_X64
        stackFrame.AddrPC.Offset = context.Rip;
        stackFrame.AddrPC.Mode = AddrModeFlat;
        stackFrame.AddrStack.Offset = context.Rsp;
        stackFrame.AddrStack.Mode = AddrModeFlat;
        stackFrame.AddrFrame.Offset = context.Rbp;
        stackFrame.AddrFrame.Mode = AddrModeFlat;
        #endif

        HANDLE process = GetCurrentProcess();
        HANDLE thread = GetCurrentThread();

        SymInitialize(process, nullptr, TRUE);

        while (StackWalk64(
            #ifdef _M_IX86
            IMAGE_FILE_MACHINE_I386
            #elif _M_X64
            IMAGE_FILE_MACHINE_AMD64
            #endif
            , process, thread, &stackFrame, &context, nullptr,
            SymFunctionTableAccess64, SymGetModuleBase64, nullptr)) {
            if (stackFrame.AddrPC.Offset == 0) {
                break;
            }
            stack.push_back(stackFrame.AddrPC.Offset);
        }

        SymCleanup(process);
        return stack;
    }

    static std::vector<uintptr_t> GetThreadStack(HANDLE hThread) {
        std::vector<uintptr_t> stack;
        CONTEXT context;
        ZeroMemory(&context, sizeof(context));
        context.ContextFlags = CONTEXT_FULL;

        if (!GetThreadContext(hThread, &context)) {
            return stack;
        }

        STACKFRAME64 stackFrame;
        ZeroMemory(&stackFrame, sizeof(stackFrame));

        #ifdef _M_IX86
        stackFrame.AddrPC.Offset = context.Eip;
        stackFrame.AddrPC.Mode = AddrModeFlat;
        stackFrame.AddrStack.Offset = context.Esp;
        stackFrame.AddrStack.Mode = AddrModeFlat;
        stackFrame.AddrFrame.Offset = context.Ebp;
        stackFrame.AddrFrame.Mode = AddrModeFlat;
        #elif _M_X64
        stackFrame.AddrPC.Offset = context.Rip;
        stackFrame.AddrPC.Mode = AddrModeFlat;
        stackFrame.AddrStack.Offset = context.Rsp;
        stackFrame.AddrStack.Mode = AddrModeFlat;
        stackFrame.AddrFrame.Offset = context.Rbp;
        stackFrame.AddrFrame.Mode = AddrModeFlat;
        #endif

        HANDLE process = GetCurrentProcess();

        SymInitialize(process, nullptr, TRUE);

        while (StackWalk64(
            #ifdef _M_IX86
            IMAGE_FILE_MACHINE_I386
            #elif _M_X64
            IMAGE_FILE_MACHINE_AMD64
            #endif
            , process, hThread, &stackFrame, &context, nullptr,
            SymFunctionTableAccess64, SymGetModuleBase64, nullptr)) {
            if (stackFrame.AddrPC.Offset == 0) {
                break;
            }
            stack.push_back(stackFrame.AddrPC.Offset);
        }

        SymCleanup(process);
        return stack;
    }
};

#endif // STACKWALKER_H