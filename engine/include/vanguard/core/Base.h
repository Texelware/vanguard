#pragma once

#include <memory>

namespace Vanguard {

    // ----------------- Unique Pointer -----------------

    template<typename T>
    using Scope = std::unique_ptr<T>;
    template<typename T, typename... Args>
    constexpr Scope<T> CraeteScope(Args&& ... args) {
        return std::make_unique<T>(std::forward<Args>(args)...);
    }

    // ----------------- Shared Pointer -----------------

    template<typename T>
    using Ref = std::shared_ptr<T>;
    template<typename T, typename... Args>
    constexpr Ref<T> CreateRef(Args&& ... args) {
        return std::make_shared<T>(std::forward<Args>(args)...);
    }


}