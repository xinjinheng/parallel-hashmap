#include "phmap.h"
#include "phmap_exceptions.h"
#include <iostream>
#include <thread>
#include <chrono>

using namespace phmap;

// 自定义异常处理函数
void custom_exception_handler(const exception& e)
{
    std::cerr << "[Custom Exception Handler] Caught exception: " << e.what() << std::endl;
    if (e.get_error_code()) {
        std::cerr << "  Error code: " << e.get_error_code().value() << " (" << e.get_error_code().message() << ")" << std::endl;
    }
    if (!e.get_context().empty()) {
        std::cerr << "  Context: " << e.get_context() << std::endl;
    }
    if (!e.get_stack_trace().empty()) {
        std::cerr << "  Stack trace:" << std::endl << e.get_stack_trace() << std::endl;
    }
}

// 示例函数，用于测试异常传播
void example_function()
{
    parallel_flat_hash_map<int, std::string> map;
    map[1] = "one";
    map[2] = "two";
    map[3] = "three";

    // 测试无效迭代器异常
    auto it = map.find(4);
    if (it == map.end()) {
        PHMAP_THROW(invalid_iterator_exception("Attempt to dereference end iterator"));
    }

    // 测试死锁异常（模拟）
    // PHMAP_THROW(deadlock_exception("Deadlock detected"));

    // 测试超时异常（模拟）
    // PHMAP_THROW(lock_timeout_exception("Lock timeout after 100ms"));
}

int main()
{
    // 设置自定义异常处理函数
    set_exception_handler(custom_exception_handler);

    try {
        example_function();
    } catch (const exception& e) {
        std::cerr << "[Main] Caught exception: " << e.what() << std::endl;
    }

    // 测试安全解引用
    parallel_flat_hash_map<int, std::string> map;
    map[1] = "one";
    auto it = map.find(1);
    std::string* val = safe_dereference(it, map.end(), "Invalid iterator in safe_dereference");
    if (val != nullptr) {
        std::cout << "Safe dereference succeeded: " << *val << std::endl;
    }

    // 测试空指针安全解引用
    std::string* null_val = safe_dereference(nullptr, "Null pointer in safe_dereference");
    if (null_val == nullptr) {
        std::cout << "Safe dereference of null pointer handled correctly" << std::endl;
    }

    return 0;
}
