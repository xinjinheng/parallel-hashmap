#include "phmap_exceptions.h"
#include <mutex>
#include <thread>
#include <algorithm>
#include <sstream>

#if defined(_MSC_VER)
#include <windows.h>
#include <dbghelp.h>
#elif defined(__GNUC__) || defined(__clang__)
#include <execinfo.h>
#include <cstdlib>
#include <cxxabi.h>
#endif

namespace phmap {

// ---------------------------------------------------------------------------
// 全局异常处理函数实现
// ---------------------------------------------------------------------------

static ExceptionHandler g_exception_handler = nullptr;
static std::mutex g_exception_handler_mutex;

void set_exception_handler(ExceptionHandler handler) noexcept
{
    std::lock_guard<std::mutex> lock(g_exception_handler_mutex);
    g_exception_handler = handler;
}

void invoke_exception_handler(const exception& e) noexcept
{
    std::lock_guard<std::mutex> lock(g_exception_handler_mutex);
    if (g_exception_handler)
    {
        try
        {
            g_exception_handler(e);
        }
        catch(...)
        {
            // 确保异常处理函数本身不会抛出异常
        }
    }
}

// ---------------------------------------------------------------------------
// 异常类的栈跟踪生成实现
// ---------------------------------------------------------------------------

void exception::generate_stack_trace() noexcept
{
    try
    {
#if defined(_MSC_VER)
        // Windows平台的栈跟踪实现
        const int max_frames = 64;
        void* stack_frames[max_frames];
        
        DWORD frames_captured = CaptureStackBackTrace(0, max_frames, stack_frames, nullptr);
        
        if (frames_captured > 0)
        {
            SymInitialize(GetCurrentProcess(), nullptr, TRUE);
            
            for (DWORD i = 0; i < frames_captured; ++i)
            {
                DWORD64 address = reinterpret_cast<DWORD64>(stack_frames[i]);
                DWORD64 displacement_symbol = 0;
                SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(malloc(sizeof(SYMBOL_INFO) + 256 * sizeof(char)));
                
                if (symbol)
                {
                    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
                    symbol->MaxNameLen = 255;
                    
                    if (SymFromAddr(GetCurrentProcess(), address, &displacement_symbol, symbol))
                    {
                        std::ostringstream oss;
                        oss << "  " << symbol->Name << " + 0x" << std::hex << displacement_symbol << std::dec << std::endl;
                        stack_trace_ += oss.str();
                    }
                    
                    free(symbol);
                }
            }
            
            SymCleanup(GetCurrentProcess());
        }
#elif defined(__GNUC__) || defined(__clang__)
        // Linux/Mac平台的栈跟踪实现
        const int max_frames = 64;
        void* stack_frames[max_frames];
        
        int frames_captured = backtrace(stack_frames, max_frames);
        if (frames_captured > 0)
        {
            char** frame_symbols = backtrace_symbols(stack_frames, frames_captured);
            
            if (frame_symbols)
            {
                for (int i = 0; i < frames_captured; ++i)
                {
                    // 尝试解析符号名称
                    char* symbol_name = nullptr;
                    char* symbol_start = strchr(frame_symbols[i], '(');
                    char* symbol_end = strchr(frame_symbols[i], '+');
                    
                    if (symbol_start && symbol_end)
                    {
                        *symbol_end = '\0';
                        symbol_name = symbol_start + 1;
                        
                        // 尝试demangle C++符号
                        int status = 0;
                        char* demangled_name = abi::__cxa_demangle(symbol_name, nullptr, nullptr, &status);
                        
                        if (status == 0 && demangled_name)
                        {
                            std::ostringstream oss;
                            oss << "  " << demangled_name << std::endl;
                            stack_trace_ += oss.str();
                            free(demangled_name);
                        }
                        else
                        {
                            std::ostringstream oss;
                            oss << "  " << symbol_name << std::endl;
                            stack_trace_ += oss.str();
                        }
                    }
                    else
                    {
                        std::ostringstream oss;
                        oss << "  " << frame_symbols[i] << std::endl;
                        stack_trace_ += oss.str();
                    }
                }
                
                free(frame_symbols);
            }
        }
#endif
    }
    catch(...)
    {
        // 确保栈跟踪生成不会抛出异常
        stack_trace_ = "Failed to generate stack trace";
    }
}

// ---------------------------------------------------------------------------
// 死锁检测工具类实现
// ---------------------------------------------------------------------------

DeadlockDetector::ThreadLockInfo DeadlockDetector::thread_lock_info_;

DeadlockDetector::DeadlockDetector() noexcept {}

DeadlockDetector::~DeadlockDetector() noexcept
{
    // 确保线程退出时释放所有持有的锁
    for (void* mutex_ptr : thread_lock_info_.held_locks)
    {
        release_lock(mutex_ptr);
    }
}

bool DeadlockDetector::try_acquire_lock(void* mutex_ptr, const std::string& lock_name) noexcept
{
    try
    {
        // 检查是否已经持有该锁
        if (holds_lock(mutex_ptr))
        {
            // 同一线程重复加锁，可能导致死锁
            std::ostringstream oss;
            oss << "Thread " << std::this_thread::get_id() 
                << " is already holding lock " << lock_name 
                << " at address 0x" << std::hex << mutex_ptr;
            
#if PHMAP_ENABLE_EXCEPTIONS
            PHMAP_THROW(deadlock_exception("Potential deadlock detected: recursive lock acquisition", oss.str()));
#endif
            return false;
        }
        
        // 记录当前尝试获取的锁
        thread_lock_info_.current_lock_name = lock_name;
        
        // 这里可以添加更复杂的死锁检测逻辑，例如检查锁的依赖关系
        
        // 假设锁获取成功，记录锁
        thread_lock_info_.held_locks.push_back(mutex_ptr);
        
        return true;
    }
    catch(...)
    {
        return false;
    }
}

void DeadlockDetector::release_lock(void* mutex_ptr) noexcept
{
    try
    {
        auto& held_locks = thread_lock_info_.held_locks;
        auto it = std::find(held_locks.begin(), held_locks.end(), mutex_ptr);
        
        if (it != held_locks.end())
        {
            held_locks.erase(it);
        }
    }
    catch(...)
    {
        // 确保释放锁不会抛出异常
    }
}

bool DeadlockDetector::holds_lock(void* mutex_ptr) const noexcept
{
    try
    {
        const auto& held_locks = thread_lock_info_.held_locks;
        return std::find(held_locks.begin(), held_locks.end(), mutex_ptr) != held_locks.end();
    }
    catch(...)
    {
        return false;
    }
}

// ---------------------------------------------------------------------------
// 全局异常处理包装函数
// ---------------------------------------------------------------------------

// 这个函数可以用来包装可能抛出异常的代码块，确保异常被适当处理
template<typename Func>
auto exception_safe_call(Func&& func) -> typename std::result_of<Func()>::type
{
    try
    {
        return std::forward<Func>(func)();
    }
    catch (const exception& e)
    {
        invoke_exception_handler(e);
        throw;
    }
    catch (const std::exception& e)
    {
        // 将标准异常转换为phmap异常
        exception phmap_e(e.what());
        invoke_exception_handler(phmap_e);
        throw phmap_e;
    }
    catch (...)
    {
        // 将未知异常转换为phmap异常
        exception phmap_e("Unknown exception");
        invoke_exception_handler(phmap_e);
        throw phmap_e;
    }
}

// 显式实例化常用类型，避免链接错误
template auto exception_safe_call<void(*)()>(void(*)()) -> void;
template auto exception_safe_call<int(*)()>(int(*)()) -> int;
template auto exception_safe_call<std::string(*)()>(std::string(*)()) -> std::string;

} // namespace phmap
