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

#include "phmap_exceptions.h"

#ifdef _WIN32
    #include <windows.h>
    #include <dbghelp.h>
#else
    #include <execinfo.h>
    #include <cxxabi.h>
    #include <cstdlib>
    #include <string>
#endif

namespace phmap {

#ifdef NDEBUG
    // Stack trace not generated in release mode
#else
    void exception::generate_stack_trace() noexcept
    {
        std::ostringstream oss;

#ifdef _WIN32
        void* stack[64];
        DWORD frames = CaptureStackBackTrace(0, 64, stack, nullptr);
        SymInitialize(GetCurrentProcess(), nullptr, TRUE);

        for (DWORD i = 0; i < frames; ++i)
        {
            DWORD64 addr = reinterpret_cast<DWORD64>(stack[i]);
            DWORD64 displacementSym = 0;
            char symbolBuffer[sizeof(SYMBOL_INFO) + 256];
            SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(symbolBuffer);
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 255;

            if (SymFromAddr(GetCurrentProcess(), addr, &displacementSym, symbol))
            {
                oss << "  " << symbol->Name << " + 0x" << std::hex << displacementSym << std::dec << std::endl;
            }
            else
            {
                oss << "  0x" << std::hex << addr << std::dec << std::endl;
            }
        }

        SymCleanup(GetCurrentProcess());
#else
        void* stack[64];
        int frames = backtrace(stack, 64);
        char** symbols = backtrace_symbols(stack, frames);

        for (int i = 0; i < frames; ++i)
        {
            char* symbol = symbols[i];
            char* mangled_name = symbol;
            char* offset_begin = nullptr;
            char* offset_end = nullptr;

            // Find the mangled name and offset
            for (char* p = symbol; *p; ++p)
            {
                if (*p == '(')
                {
                    mangled_name = p + 1;
                }
                else if (*p == '+')
                {
                    offset_begin = p;
                }
                else if (*p == ')')
                {
                    offset_end = p;
                    break;
                }
            }

            if (mangled_name && offset_begin && offset_end)
            {
                *offset_begin = '\0';
                *offset_end = '\0';

                int status;
                char* demangled_name = abi::__cxa_demangle(mangled_name, nullptr, nullptr, &status);

                if (status == 0)
                {
                    oss << "  " << demangled_name << " + " << offset_begin + 1 << std::endl;
                    free(demangled_name);
                }
                else
                {
                    oss << "  " << mangled_name << " + " << offset_begin + 1 << std::endl;
                }
            }
            else
            {
                oss << "  " << symbol << std::endl;
            }
        }

        free(symbols);
#endif

        stack_trace_ = oss.str();
    }
#endif

static exception_handler_t g_exception_handler = nullptr;

void set_exception_handler(exception_handler_t handler) noexcept
{
    g_exception_handler = handler;
}

exception_handler_t get_exception_handler() noexcept
{
    return g_exception_handler;
}

} // namespace phmap
