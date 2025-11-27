#if !defined(phmap_exceptions_h_guard_)
#define phmap_exceptions_h_guard_

// ---------------------------------------------------------------------------
// Copyright (c) 2019, Gregory Popovitch - greg7mdp@gmail.com
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      https://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
// ---------------------------------------------------------------------------

#include <exception>
#include <string>
#include <chrono>
#include <cstdint>
#include <sstream>
#include <vector>

#include "phmap_config.h"

// 宏定义，用于控制异常机制的启用/禁用
#ifndef PHMAP_DISABLE_EXCEPTIONS
#define PHMAP_ENABLE_EXCEPTIONS 1
#else
#define PHMAP_ENABLE_EXCEPTIONS 0
#endif

// 宏定义，用于条件编译异常相关代码
#if PHMAP_ENABLE_EXCEPTIONS
#define PHMAP_THROW(exception) throw exception
#define PHMAP_TRY try
#define PHMAP_CATCH catch
#define PHMAP_CATCH_ALL catch(...)
#else
#define PHMAP_THROW(exception) assert(false && "Exception would be thrown: " #exception)
#define PHMAP_TRY if (true)
#define PHMAP_CATCH if (false)
#define PHMAP_CATCH_ALL if (false)
#endif

namespace phmap {

// 前置声明，用于异常上下文信息
class RawHashMapBase;
class ParallelHashMapBase;

// ---------------------------------------------------------------------------
// 异常基类
// ---------------------------------------------------------------------------
class exception : public std::exception
{
public:
    exception() noexcept;
    explicit exception(const std::string& what_arg) noexcept;
    exception(const std::string& what_arg, int error_code) noexcept;
    exception(const exception& other) noexcept;
    exception& operator=(const exception& other) noexcept;
    virtual ~exception() noexcept;

    virtual const char* what() const noexcept override;
    int error_code() const noexcept;
    virtual const std::string& get_context() const noexcept;
    
    // 仅在调试模式下可用
    const std::string& get_stack_trace() const noexcept;
    
    // 设置哈希表上下文信息（供内部使用）
    void set_hash_map_context(const RawHashMapBase* map) noexcept;
    void set_parallel_hash_map_context(const ParallelHashMapBase* map) noexcept;

protected:
    void generate_stack_trace() noexcept;
    void build_context_string() noexcept;

    std::string what_;
    int error_code_;
    std::string context_;
    
#if !defined(NDEBUG)
    std::string stack_trace_;
#endif
    
    // 哈希表上下文信息（可选）
    const RawHashMapBase* map_context_;
    const ParallelHashMapBase* parallel_map_context_;
};

// ---------------------------------------------------------------------------
// 空指针异常
// ---------------------------------------------------------------------------
class nullptr_exception : public exception
{
public:
    nullptr_exception() noexcept;
    explicit nullptr_exception(const std::string& what_arg) noexcept;
    explicit nullptr_exception(const std::string& what_arg, const std::string& details) noexcept;
    
    const std::string& get_details() const noexcept;
    
private:
    std::string details_;
};

// ---------------------------------------------------------------------------
// 无效迭代器异常
// ---------------------------------------------------------------------------
class invalid_iterator_exception : public exception
{
public:
    invalid_iterator_exception() noexcept;
    explicit invalid_iterator_exception(const std::string& what_arg) noexcept;
    explicit invalid_iterator_exception(const std::string& what_arg, const std::string& iterator_state) noexcept;
    
    const std::string& get_iterator_state() const noexcept;
    
private:
    std::string iterator_state_;
};

// ---------------------------------------------------------------------------
// 死锁异常
// ---------------------------------------------------------------------------
class deadlock_exception : public exception
{
public:
    deadlock_exception() noexcept;
    explicit deadlock_exception(const std::string& what_arg) noexcept;
    deadlock_exception(const std::string& what_arg, const std::string& lock_info) noexcept;
    
    const std::string& get_lock_info() const noexcept;
    
private:
    std::string lock_info_;
};

// ---------------------------------------------------------------------------
// 并发修改异常
// ---------------------------------------------------------------------------
class concurrent_modification_exception : public exception
{
public:
    concurrent_modification_exception() noexcept;
    explicit concurrent_modification_exception(const std::string& what_arg) noexcept;
    concurrent_modification_exception(const std::string& what_arg, 
                                     size_t expected_version, 
                                     size_t actual_version) noexcept;
    
    size_t get_expected_version() const noexcept;
    size_t get_actual_version() const noexcept;
    
private:
    size_t expected_version_;
    size_t actual_version_;
};

// ---------------------------------------------------------------------------
// 锁超时异常
// ---------------------------------------------------------------------------
class lock_timeout_exception : public exception
{
public:
    lock_timeout_exception() noexcept;
    explicit lock_timeout_exception(const std::string& what_arg) noexcept;
    lock_timeout_exception(const std::string& what_arg, 
                          const std::chrono::nanoseconds& timeout) noexcept;
    
    const std::chrono::nanoseconds& get_timeout() const noexcept;
    
private:
    std::chrono::nanoseconds timeout_;
};

// ---------------------------------------------------------------------------
// 文件打开异常
// ---------------------------------------------------------------------------
class file_open_exception : public exception
{
public:
    file_open_exception() noexcept;
    explicit file_open_exception(const std::string& what_arg) noexcept;
    file_open_exception(const std::string& what_arg, 
                       const std::string& filename) noexcept;
    
    const std::string& get_filename() const noexcept;
    
private:
    std::string filename_;
};

// ---------------------------------------------------------------------------
// IO超时异常
// ---------------------------------------------------------------------------
class io_timeout_exception : public exception
{
public:
    io_timeout_exception() noexcept;
    explicit io_timeout_exception(const std::string& what_arg) noexcept;
    io_timeout_exception(const std::string& what_arg, 
                        const std::chrono::nanoseconds& elapsed_time) noexcept;
    
    const std::chrono::nanoseconds& get_elapsed_time() const noexcept;
    
private:
    std::chrono::nanoseconds elapsed_time_;
};

// ---------------------------------------------------------------------------
// 数据损坏异常
// ---------------------------------------------------------------------------
class data_corruption_exception : public exception
{
public:
    data_corruption_exception() noexcept;
    explicit data_corruption_exception(const std::string& what_arg) noexcept;
    data_corruption_exception(const std::string& what_arg, 
                             const std::string& corruption_details) noexcept;
    
    const std::string& get_corruption_details() const noexcept;
    
private:
    std::string corruption_details_;
};

// ---------------------------------------------------------------------------
// 序列化超时异常
// ---------------------------------------------------------------------------
class serialization_timeout_exception : public exception
{
public:
    serialization_timeout_exception() noexcept;
    explicit serialization_timeout_exception(const std::string& what_arg) noexcept;
    serialization_timeout_exception(const std::string& what_arg, 
                                   const std::chrono::nanoseconds& elapsed_time) noexcept;
    
    const std::chrono::nanoseconds& get_elapsed_time() const noexcept;
    
private:
    std::chrono::nanoseconds elapsed_time_;
};

// ---------------------------------------------------------------------------
// 内存异常
// ---------------------------------------------------------------------------
class memory_exception : public exception
{
public:
    memory_exception() noexcept;
    explicit memory_exception(const std::string& what_arg) noexcept;
    memory_exception(const std::string& what_arg, 
                    size_t requested_size, 
                    int system_error_code) noexcept;
    
    size_t get_requested_size() const noexcept;
    int get_system_error_code() const noexcept;
    
private:
    size_t requested_size_;
    int system_error_code_;
};

// ---------------------------------------------------------------------------
// 安全解引用模板函数
// ---------------------------------------------------------------------------
template<typename T>
T& safe_dereference(T* ptr, const std::string& error_msg = "Null pointer dereference")
{
#if PHMAP_ENABLE_EXCEPTIONS
    if (ptr == nullptr)
    {
        PHMAP_THROW(nullptr_exception(error_msg));
    }
#endif
    return *ptr;
}

template<typename T>
const T& safe_dereference(const T* ptr, const std::string& error_msg = "Null pointer dereference")
{
#if PHMAP_ENABLE_EXCEPTIONS
    if (ptr == nullptr)
    {
        PHMAP_THROW(nullptr_exception(error_msg));
    }
#endif
    return *ptr;
}

// ---------------------------------------------------------------------------
// 超时检查回调类型
// ---------------------------------------------------------------------------
typedef std::function<bool()> TimeoutCallback;

// ---------------------------------------------------------------------------
// 异常处理回调类型
// ---------------------------------------------------------------------------
typedef std::function<void(const exception&)> ExceptionHandler;

// ---------------------------------------------------------------------------
// 全局异常处理函数
// ---------------------------------------------------------------------------
void set_exception_handler(ExceptionHandler handler) noexcept;
void invoke_exception_handler(const exception& e) noexcept;

// ---------------------------------------------------------------------------
// 哈希表基类（用于提供异常上下文信息）
// ---------------------------------------------------------------------------
class RawHashMapBase
{
public:
    virtual ~RawHashMapBase() noexcept = default;
    
    virtual size_t size() const noexcept = 0;
    virtual size_t capacity() const noexcept = 0;
    virtual float load_factor() const noexcept = 0;
    virtual std::string get_type_name() const noexcept = 0;
    
    std::string get_context_string() const noexcept
    {
        std::ostringstream oss;
        oss << "HashMap(type: " << get_type_name() 
            << ", size: " << size() 
            << ", capacity: " << capacity()
            << ", load_factor: " << load_factor() << ")";
        return oss.str();
    }
};

// ---------------------------------------------------------------------------
// 并行哈希表基类（用于提供异常上下文信息）
// ---------------------------------------------------------------------------
class ParallelHashMapBase : public RawHashMapBase
{
public:
    virtual ~ParallelHashMapBase() noexcept = default;
    
    virtual size_t num_submaps() const noexcept = 0;
    virtual const std::vector<size_t>& get_submap_sizes() const noexcept = 0;
    
    std::string get_context_string() const noexcept
    {
        std::ostringstream oss;
        oss << "ParallelHashMap(type: " << get_type_name() 
            << ", size: " << size() 
            << ", capacity: " << capacity()
            << ", load_factor: " << load_factor()
            << ", num_submaps: " << num_submaps()
            << ", submap_sizes: [";
            
        const auto& sizes = get_submap_sizes();
        for (size_t i = 0; i < sizes.size(); ++i)
        {
            if (i > 0) oss << ", ";
            oss << sizes[i];
        }
        oss << "])";
        return oss.str();
    }
};

// ---------------------------------------------------------------------------
// 死锁检测工具类
// ---------------------------------------------------------------------------
class DeadlockDetector
{
public:
    DeadlockDetector() noexcept;
    ~DeadlockDetector() noexcept;
    
    // 尝试获取锁，返回true表示成功，false表示可能死锁
    bool try_acquire_lock(void* mutex_ptr, const std::string& lock_name = "") noexcept;
    
    // 释放锁
    void release_lock(void* mutex_ptr) noexcept;
    
    // 检查是否已经持有锁
    bool holds_lock(void* mutex_ptr) const noexcept;
    
private:
    // 线程本地存储，记录当前线程持有的锁
    struct ThreadLockInfo
    {
        std::vector<void*> held_locks;
        std::string current_lock_name;
    };
    
    static thread_local ThreadLockInfo thread_lock_info_;
};

// ---------------------------------------------------------------------------
// 版本控制工具类
// ---------------------------------------------------------------------------
class VersionController
{
public:
    VersionController() noexcept : version_(0) {}
    
    // 获取当前版本
    size_t get_version() const noexcept { return version_; }
    
    // 递增版本（修改操作时调用）
    void increment_version() noexcept { ++version_; }
    
    // 检查版本是否匹配
    bool check_version(size_t expected_version) const noexcept 
    { 
        return version_ == expected_version; 
    }
    
private:
    std::atomic<size_t> version_;
};

// ---------------------------------------------------------------------------
// 超时辅助函数
// ---------------------------------------------------------------------------
template<typename Clock = std::chrono::steady_clock>
bool is_timeout(const typename Clock::time_point& start_time, 
               const typename Clock::duration& timeout) noexcept
{
    if (timeout <= typename Clock::duration::zero())
        return false;
    
    return Clock::now() - start_time > timeout;
}

// ---------------------------------------------------------------------------
// 异常实现细节（内联函数）
// ---------------------------------------------------------------------------

inline exception::exception() noexcept 
    : what_("phmap exception"), error_code_(0), map_context_(nullptr), parallel_map_context_(nullptr)
{
#if !defined(NDEBUG)
    generate_stack_trace();
#endif
}

inline exception::exception(const std::string& what_arg) noexcept 
    : what_(what_arg), error_code_(0), map_context_(nullptr), parallel_map_context_(nullptr)
{
#if !defined(NDEBUG)
    generate_stack_trace();
#endif
}

inline exception::exception(const std::string& what_arg, int error_code) noexcept 
    : what_(what_arg), error_code_(error_code), map_context_(nullptr), parallel_map_context_(nullptr)
{
#if !defined(NDEBUG)
    generate_stack_trace();
#endif
}

inline exception::exception(const exception& other) noexcept 
    : what_(other.what_), 
      error_code_(other.error_code_), 
      context_(other.context_),
      map_context_(other.map_context_),
      parallel_map_context_(other.parallel_map_context_)
{
#if !defined(NDEBUG)
    stack_trace_ = other.stack_trace_;
#endif
}

inline exception& exception::operator=(const exception& other) noexcept
{
    if (this != &other)
    {
        what_ = other.what_;
        error_code_ = other.error_code_;
        context_ = other.context_;
        map_context_ = other.map_context_;
        parallel_map_context_ = other.parallel_map_context_;
#if !defined(NDEBUG)
        stack_trace_ = other.stack_trace_;
#endif
    }
    return *this;
}

inline exception::~exception() noexcept {}

inline const char* exception::what() const noexcept
{
    return what_.c_str();
}

inline int exception::error_code() const noexcept
{
    return error_code_;
}

inline const std::string& exception::get_context() const noexcept
{
    return context_;
}

inline const std::string& exception::get_stack_trace() const noexcept
{
#if !defined(NDEBUG)
    return stack_trace_;
#else
    static const std::string empty_string;
    return empty_string;
#endif
}

inline void exception::set_hash_map_context(const RawHashMapBase* map) noexcept
{
    map_context_ = map;
    build_context_string();
}

inline void exception::set_parallel_hash_map_context(const ParallelHashMapBase* map) noexcept
{
    parallel_map_context_ = map;
    build_context_string();
}

inline void exception::build_context_string() noexcept
{
    if (parallel_map_context_)
    {
        context_ = parallel_map_context_->get_context_string();
    }
    else if (map_context_)
    {
        context_ = map_context_->get_context_string();
    }
    else
    {
        context_ = "No hash map context available";
    }
}

// ---------------------------------------------------------------------------
// nullptr_exception 实现
// ---------------------------------------------------------------------------

inline nullptr_exception::nullptr_exception() noexcept 
    : exception("Null pointer exception") {}

inline nullptr_exception::nullptr_exception(const std::string& what_arg) noexcept 
    : exception(what_arg) {}

inline nullptr_exception::nullptr_exception(const std::string& what_arg, const std::string& details) noexcept 
    : exception(what_arg), details_(details) {}

inline const std::string& nullptr_exception::get_details() const noexcept
{
    return details_;
}

// ---------------------------------------------------------------------------
// invalid_iterator_exception 实现
// ---------------------------------------------------------------------------

inline invalid_iterator_exception::invalid_iterator_exception() noexcept 
    : exception("Invalid iterator exception") {}

inline invalid_iterator_exception::invalid_iterator_exception(const std::string& what_arg) noexcept 
    : exception(what_arg) {}

inline invalid_iterator_exception::invalid_iterator_exception(const std::string& what_arg, const std::string& iterator_state) noexcept 
    : exception(what_arg), iterator_state_(iterator_state) {}

inline const std::string& invalid_iterator_exception::get_iterator_state() const noexcept
{
    return iterator_state_;
}

// ---------------------------------------------------------------------------
// deadlock_exception 实现
// ---------------------------------------------------------------------------

inline deadlock_exception::deadlock_exception() noexcept 
    : exception("Deadlock detected") {}

inline deadlock_exception::deadlock_exception(const std::string& what_arg) noexcept 
    : exception(what_arg) {}

inline deadlock_exception::deadlock_exception(const std::string& what_arg, const std::string& lock_info) noexcept 
    : exception(what_arg), lock_info_(lock_info) {}

inline const std::string& deadlock_exception::get_lock_info() const noexcept
{
    return lock_info_;
}

// ---------------------------------------------------------------------------
// concurrent_modification_exception 实现
// ---------------------------------------------------------------------------

inline concurrent_modification_exception::concurrent_modification_exception() noexcept 
    : exception("Concurrent modification detected"), expected_version_(0), actual_version_(0) {}

inline concurrent_modification_exception::concurrent_modification_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), expected_version_(0), actual_version_(0) {}

inline concurrent_modification_exception::concurrent_modification_exception(const std::string& what_arg, 
                                                                           size_t expected_version, 
                                                                           size_t actual_version) noexcept 
    : exception(what_arg), expected_version_(expected_version), actual_version_(actual_version) {}

inline size_t concurrent_modification_exception::get_expected_version() const noexcept
{
    return expected_version_;
}

inline size_t concurrent_modification_exception::get_actual_version() const noexcept
{
    return actual_version_;
}

// ---------------------------------------------------------------------------
// lock_timeout_exception 实现
// ---------------------------------------------------------------------------

inline lock_timeout_exception::lock_timeout_exception() noexcept 
    : exception("Lock acquisition timeout"), timeout_(std::chrono::nanoseconds::zero()) {}

inline lock_timeout_exception::lock_timeout_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), timeout_(std::chrono::nanoseconds::zero()) {}

inline lock_timeout_exception::lock_timeout_exception(const std::string& what_arg, 
                                                     const std::chrono::nanoseconds& timeout) noexcept 
    : exception(what_arg), timeout_(timeout) {}

inline const std::chrono::nanoseconds& lock_timeout_exception::get_timeout() const noexcept
{
    return timeout_;
}

// ---------------------------------------------------------------------------
// file_open_exception 实现
// ---------------------------------------------------------------------------

inline file_open_exception::file_open_exception() noexcept 
    : exception("File open failed"), filename_("") {}

inline file_open_exception::file_open_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), filename_("") {}

inline file_open_exception::file_open_exception(const std::string& what_arg, 
                                               const std::string& filename) noexcept 
    : exception(what_arg), filename_(filename) {}

inline const std::string& file_open_exception::get_filename() const noexcept
{
    return filename_;
}

// ---------------------------------------------------------------------------
// io_timeout_exception 实现
// ---------------------------------------------------------------------------

inline io_timeout_exception::io_timeout_exception() noexcept 
    : exception("IO operation timed out"), elapsed_time_(std::chrono::nanoseconds::zero()) {}

inline io_timeout_exception::io_timeout_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), elapsed_time_(std::chrono::nanoseconds::zero()) {}

inline io_timeout_exception::io_timeout_exception(const std::string& what_arg, 
                                                 const std::chrono::nanoseconds& elapsed_time) noexcept 
    : exception(what_arg), elapsed_time_(elapsed_time) {}

inline const std::chrono::nanoseconds& io_timeout_exception::get_elapsed_time() const noexcept
{
    return elapsed_time_;
}

// ---------------------------------------------------------------------------
// data_corruption_exception 实现
// ---------------------------------------------------------------------------

inline data_corruption_exception::data_corruption_exception() noexcept 
    : exception("Data corruption detected"), corruption_details_("") {}

inline data_corruption_exception::data_corruption_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), corruption_details_("") {}

inline data_corruption_exception::data_corruption_exception(const std::string& what_arg, 
                                                           const std::string& corruption_details) noexcept 
    : exception(what_arg), corruption_details_(corruption_details) {}

inline const std::string& data_corruption_exception::get_corruption_details() const noexcept
{
    return corruption_details_;
}

// ---------------------------------------------------------------------------
// serialization_timeout_exception 实现
// ---------------------------------------------------------------------------

inline serialization_timeout_exception::serialization_timeout_exception() noexcept 
    : exception("Serialization timed out"), elapsed_time_(std::chrono::nanoseconds::zero()) {}

inline serialization_timeout_exception::serialization_timeout_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), elapsed_time_(std::chrono::nanoseconds::zero()) {}

inline serialization_timeout_exception::serialization_timeout_exception(const std::string& what_arg, 
                                                                       const std::chrono::nanoseconds& elapsed_time) noexcept 
    : exception(what_arg), elapsed_time_(elapsed_time) {}

inline const std::chrono::nanoseconds& serialization_timeout_exception::get_elapsed_time() const noexcept
{
    return elapsed_time_;
}

// ---------------------------------------------------------------------------
// memory_exception 实现
// ---------------------------------------------------------------------------

inline memory_exception::memory_exception() noexcept 
    : exception("Memory allocation failed"), requested_size_(0), system_error_code_(0) {}

inline memory_exception::memory_exception(const std::string& what_arg) noexcept 
    : exception(what_arg), requested_size_(0), system_error_code_(0) {}

inline memory_exception::memory_exception(const std::string& what_arg,
                                             size_t requested_size,
                                             int system_error_code) noexcept
    : exception(what_arg), requested_size_(requested_size), system_error_code_(system_error_code) {}
    : exception(what_arg), requested_size_(requested_size), system_error_code_(system_error_code) {}

inline size_t memory_exception::get_requested_size() const noexcept
{
    return requested_size_;
}

inline int memory_exception::get_system_error_code() const noexcept
{
    return system_error_code_;
}

} // namespace phmap

#endif // phmap_exceptions_h_guard_
