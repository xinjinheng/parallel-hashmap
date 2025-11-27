// Copyright 2020-2024 Mattia Basaglia
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <exception>
#include <string>
#include <chrono>
#include <system_error>
#include <sstream>

#ifdef PHMAP_DISABLE_EXCEPTIONS
    #define PHMAP_THROW(ex) assert(false && #ex)
#else
    #define PHMAP_THROW(ex) do { \
        phmap::exception& e = (ex); \
        phmap::exception_handler_t handler = phmap::get_exception_handler(); \
        if (handler != nullptr) { \
            handler(e); \
        } \
        throw(e); \
    } while(0)
#endif

namespace phmap {

/**
 * @brief Base class for all parallel-hashmap exceptions
 * 
 * This class inherits from std::exception and provides additional functionality
 * such as error codes, context information, and optional stack traces.
 */
class exception : public std::exception
{
public:
    /**
     * @brief Construct an exception with a message
     * 
     * @param msg The error message
     */
    explicit exception(std::string msg)
        : msg_(std::move(msg))
    {
#ifdef NDEBUG
        // Stack trace not generated in release mode
#else
        generate_stack_trace();
#endif
    }

    /**
     * @brief Construct an exception with a message and error code
     * 
     * @param msg The error message
     * @param ec The error code
     */
    exception(std::string msg, std::error_code ec)
        : msg_(std::move(msg)), ec_(ec)
    {
#ifdef NDEBUG
        // Stack trace not generated in release mode
#else
        generate_stack_trace();
#endif
    }

    /**
     * @brief Get the error message
     * 
     * @return const char* The error message
     */
    const char* what() const noexcept override
    {
        return msg_.c_str();
    }

    /**
     * @brief Get the error code
     * 
     * @return const std::error_code& The error code
     */
    const std::error_code& code() const noexcept
    {
        return ec_;
    }

    /**
     * @brief Get the context information
     * 
     * @return const std::string& The context information
     */
    virtual const std::string& get_context() const noexcept
    {
        return context_;
    }

    /**
     * @brief Set the context information
     * 
     * @param ctx The context information
     */
    void set_context(std::string ctx) noexcept
    {
        context_ = std::move(ctx);
    }

    /**
     * @brief Get the stack trace (if available)
     * 
     * @return const std::string& The stack trace
     */
    const std::string& get_stack_trace() const noexcept
    {
        return stack_trace_;
    }

protected:
    std::string msg_;
    std::error_code ec_;
    std::string context_;
    std::string stack_trace_;

#ifdef NDEBUG
    // Stack trace not generated in release mode
#else
    /**
     * @brief Generate a stack trace
     * 
     * This function is called in debug mode to generate a stack trace.
     */
    void generate_stack_trace() noexcept;
#endif
};

/**
 * @brief Exception thrown when a null pointer is encountered
 */
class nullptr_exception : public exception
{
public:
    explicit nullptr_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when an invalid iterator is used
 */
class invalid_iterator_exception : public exception
{
public:
    explicit invalid_iterator_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when a deadlock is detected
 */
class deadlock_exception : public exception
{
public:
    explicit deadlock_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when concurrent modification is detected
 */
class concurrent_modification_exception : public exception
{
public:
    explicit concurrent_modification_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when a lock acquisition times out
 */
class lock_timeout_exception : public exception
{
public:
    explicit lock_timeout_exception(std::string msg, std::chrono::milliseconds timeout)
        : exception(std::move(msg)), timeout_(timeout)
    {}

    /**
     * @brief Get the timeout duration
     * 
     * @return std::chrono::milliseconds The timeout duration
     */
    std::chrono::milliseconds timeout() const noexcept
    {
        return timeout_;
    }

private:
    std::chrono::milliseconds timeout_;
};

/**
 * @brief Exception thrown when a file cannot be opened
 */
class file_open_exception : public exception
{
public:
    explicit file_open_exception(std::string msg, std::string filename)
        : exception(std::move(msg)), filename_(std::move(filename))
    {}

    /**
     * @brief Get the filename that failed to open
     * 
     * @return const std::string& The filename
     */
    const std::string& filename() const noexcept
    {
        return filename_;
    }

private:
    std::string filename_;
};

/**
 * @brief Exception thrown when an IO operation times out
 */
class io_timeout_exception : public exception
{
public:
    explicit io_timeout_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when data corruption is detected
 */
class data_corruption_exception : public exception
{
public:
    explicit data_corruption_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when serialization/deserialization times out
 */
class serialization_timeout_exception : public exception
{
public:
    explicit serialization_timeout_exception(std::string msg)
        : exception(std::move(msg))
    {}
};

/**
 * @brief Exception thrown when a memory operation fails
 */
class memory_exception : public exception
{
public:
    explicit memory_exception(std::string msg, std::error_code ec)
        : exception(std::move(msg), ec)
    {}
};

/**
 * @brief Safe dereference a pointer
 * 
 * This template function safely dereferences a pointer and throws a nullptr_exception
 * if the pointer is null.
 * 
 * @tparam T The type of the pointer
 * @param ptr The pointer to dereference
 * @param msg The error message to use if the pointer is null
 * @return T& A reference to the object pointed to by ptr
 * @throws nullptr_exception If ptr is null
 */
template <typename T>
T& safe_dereference(T* ptr, const std::string& msg = "Null pointer dereference")
{
    if (ptr == nullptr)
    {
        PHMAP_THROW(nullptr_exception(msg));
    }
    return *ptr;
}

/**
 * @brief Safe dereference a const pointer
 * 
 * This template function safely dereferences a const pointer and throws a nullptr_exception
 * if the pointer is null.
 * 
 * @tparam T The type of the pointer
 * @param ptr The const pointer to dereference
 * @param msg The error message to use if the pointer is null
 * @return const T& A const reference to the object pointed to by ptr
 * @throws nullptr_exception If ptr is null
 */
template <typename T>
const T& safe_dereference(const T* ptr, const std::string& msg = "Null pointer dereference")
{
    if (ptr == nullptr)
    {
        PHMAP_THROW(nullptr_exception(msg));
    }
    return *ptr;
}

/**
 * @brief Type of the exception handler callback
 */
typedef void (*exception_handler_t)(const exception& ex);

/**
 * @brief Set the global exception handler
 * 
 * This function sets a global exception handler that will be called whenever a
 * parallel-hashmap exception is thrown.
 * 
 * @param handler The exception handler callback
 */
void set_exception_handler(exception_handler_t handler) noexcept;

/**
 * @brief Get the global exception handler
 * 
 * @return exception_handler_t The current exception handler
 */
exception_handler_t get_exception_handler() noexcept;

} // namespace phmap
