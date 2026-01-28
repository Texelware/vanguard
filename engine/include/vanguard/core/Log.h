#pragma once

#include <memory>
#include <spdlog/spdlog.h>

namespace Vanguard::core
{

    class Log
    {
    public:
        static void Init();

        inline static std::shared_ptr<spdlog::logger> &GetCoreLogger() { return s_CoreLogger; }
        inline static std::shared_ptr<spdlog::logger> &GetClientLogger() { return s_ClientLogger; }

    private:
        static std::shared_ptr<spdlog::logger> s_CoreLogger;
        static std::shared_ptr<spdlog::logger> s_ClientLogger;
    };
}

#define VG_CORE_ERROR(...) ::Vanguard::core::Log::GetCoreLogger()->error(__VA_ARGS__)
#define VG_CORE_WARN(...) ::Vanguard::core::Log::GetCoreLogger()->warn(__VA_ARGS__)
#define VG_CORE_INFO(...) ::Vanguard::core::Log::GetCoreLogger()->info(__VA_ARGS__)

#define VG_ERROR(...) ::Vanguard::core::Log::GetClientLogger()->error(__VA_ARGS__)
#define VG_WARN(...) ::Vanguard::core::Log::GetClientLogger()->warn(__VA_ARGS__)
#define VG_INFO(...) ::Vanguard::core::Log::GetClientLogger()->info(__VA_ARGS__)
