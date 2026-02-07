#pragma once

#include <functional>
#include <vector>
#include <memory>
#include <algorithm>

namespace Vanguard::core
{
    /**
     * @brief Handle returned when binding to a delegate
     * Used to unbind later
     */
    class DelegateHandle
    {
    public:
        DelegateHandle() : m_ID(s_NextID++) {}
        
        bool IsValid() const { return m_ID != 0; }
        void Reset() { m_ID = 0; }
        
        bool operator==(const DelegateHandle& Other) const { return m_ID == Other.m_ID; }
        bool operator!=(const DelegateHandle& Other) const { return m_ID != Other.m_ID; }
        
    private:
        uint64_t m_ID = 0;
        static inline uint64_t s_NextID = 1;
        
        friend class DelegateHandleHash;
    };
    
    /**
     * @brief Hash function for DelegateHandle (for unordered_map)
     */
    struct DelegateHandleHash
    {
        size_t operator()(const DelegateHandle& Handle) const
        {
            return std::hash<uint64_t>()(Handle.m_ID);
        }
    };

    /**
     * @brief Multicast Delegate - allows multiple functions to be bound and called
     * 
     * Similar to Unreal Engine's TMulticastDelegate but using modern C++.
     * All bound functions are called when Broadcast() is invoked.
     * 
     * Usage:
     * @code
     * MulticastDelegate<int, float> OnDamageReceived;
     * 
     * // Bind lambda
     * auto handle = OnDamageReceived.AddLambda([](int damage, float multiplier) {
     *     VG_CORE_INFO("Damage: {}", damage * multiplier);
     * });
     * 
     * // Bind member function
     * OnDamageReceived.AddRaw(this, &MyClass::OnDamage);
     * 
     * // Broadcast to all listeners
     * OnDamageReceived.Broadcast(50, 1.5f);
     * 
     * // Unbind
     * OnDamageReceived.Remove(handle);
     * @endcode
     * 
     * @tparam Args Parameter types for the delegate
     */
    template<typename... Args>
    class MulticastDelegate
    {
    private:
        struct DelegateBinding
        {
            DelegateHandle Handle;
            std::function<void(Args...)> Callback;
        };

    public:
        MulticastDelegate() = default;
        ~MulticastDelegate() = default;

        // Non-copyable but movable
        MulticastDelegate(const MulticastDelegate&) = delete;
        MulticastDelegate& operator=(const MulticastDelegate&) = delete;
        MulticastDelegate(MulticastDelegate&&) = default;
        MulticastDelegate& operator=(MulticastDelegate&&) = default;

        /**
         * @brief Bind a lambda or std::function
         * @param Func Lambda or callable object
         * @return Handle to unbind later
         */
        DelegateHandle AddLambda(std::function<void(Args...)> Func)
        {
            DelegateHandle Handle;
            m_Bindings.push_back({ Handle, std::move(Func) });
            return Handle;
        }

        /**
         * @brief Bind a raw function pointer
         * @param Func Function pointer
         * @return Handle to unbind later
         */
        DelegateHandle AddStatic(void(*Func)(Args...))
        {
            return AddLambda(Func);
        }

        /**
         * @brief Bind a member function
         * @tparam T Class type
         * @param Object Instance pointer
         * @param Func Member function pointer
         * @return Handle to unbind later
         */
        template<typename T>
        DelegateHandle AddRaw(T* Object, void(T::*Func)(Args...))
        {
            return AddLambda([Object, Func](Args... args) {
                (Object->*Func)(args...);
            });
        }

        /**
         * @brief Bind a const member function
         * @tparam T Class type
         * @param Object Instance pointer
         * @param Func Const member function pointer
         * @return Handle to unbind later
         */
        template<typename T>
        DelegateHandle AddRaw(T* Object, void(T::*Func)(Args...) const)
        {
            return AddLambda([Object, Func](Args... args) {
                (Object->*Func)(args...);
            });
        }

        /**
         * @brief Bind with shared_ptr (automatically unbinds when object is destroyed)
         * @tparam T Class type
         * @param Object Shared pointer to instance
         * @param Func Member function pointer
         * @return Handle to unbind later
         */
        template<typename T>
        DelegateHandle AddSP(std::shared_ptr<T> Object, void(T::*Func)(Args...))
        {
            std::weak_ptr<T> WeakPtr = Object;
            return AddLambda([WeakPtr, Func](Args... args) {
                if (auto Locked = WeakPtr.lock())
                {
                    (Locked.get()->*Func)(args...);
                }
            });
        }

        /**
         * @brief Remove a specific binding
         * @param Handle Handle returned from Add* methods
         */
        void Remove(DelegateHandle Handle)
        {
            m_Bindings.erase(
                std::remove_if(m_Bindings.begin(), m_Bindings.end(),
                    [Handle](const DelegateBinding& Binding) {
                        return Binding.Handle == Handle;
                    }),
                m_Bindings.end()
            );
        }

        /**
         * @brief Remove all bindings
         */
        void Clear()
        {
            m_Bindings.clear();
        }

        /**
         * @brief Broadcast to all bound functions
         * @param Args Arguments to pass to all callbacks
         */
        void Broadcast(Args... args) const
        {
            // Copy bindings to allow modification during broadcast
            auto BindingsCopy = m_Bindings;
            
            for (const auto& Binding : BindingsCopy)
            {
                if (Binding.Callback)
                {
                    Binding.Callback(args...);
                }
            }
        }

        /**
         * @brief Check if any functions are bound
         */
        bool IsBound() const
        {
            return !m_Bindings.empty();
        }

        /**
         * @brief Get number of bound functions
         */
        size_t GetBindingCount() const
        {
            return m_Bindings.size();
        }

    private:
        std::vector<DelegateBinding> m_Bindings;
    };

    /**
     * @brief Single-cast Delegate - only one function can be bound at a time
     * 
     * Similar to Unreal's TDelegate.
     * Useful when only one listener should handle an event.
     * 
     * @tparam Args Parameter types for the delegate
     */
    template<typename... Args>
    class Delegate
    {
    public:
        Delegate() = default;
        ~Delegate() = default;

        /**
         * @brief Bind a lambda or std::function (replaces previous binding)
         */
        void BindLambda(std::function<void(Args...)> Func)
        {
            m_Callback = std::move(Func);
        }

        /**
         * @brief Bind a static function
         */
        void BindStatic(void(*Func)(Args...))
        {
            m_Callback = Func;
        }

        /**
         * @brief Bind a member function
         */
        template<typename T>
        void BindRaw(T* Object, void(T::*Func)(Args...))
        {
            m_Callback = [Object, Func](Args... args) {
                (Object->*Func)(args...);
            };
        }

        /**
         * @brief Unbind current function
         */
        void Unbind()
        {
            m_Callback = nullptr;
        }

        /**
         * @brief Execute the bound function
         */
        void Execute(Args... args) const
        {
            if (m_Callback)
            {
                m_Callback(args...);
            }
        }

        /**
         * @brief Execute if bound (same as Execute)
         */
        void ExecuteIfBound(Args... args) const
        {
            Execute(args...);
        }

        /**
         * @brief Check if a function is bound
         */
        bool IsBound() const
        {
            return m_Callback != nullptr;
        }

    private:
        std::function<void(Args...)> m_Callback;
    };

} // namespace Vanguard::core

/**
 * @brief Macro to declare a multicast delegate type
 * Similar to Unreal's DECLARE_MULTICAST_DELEGATE_*
 * 
 * Usage:
 * VANGUARD_DECLARE_MULTICAST_DELEGATE(FOnPlayerDied);
 * VANGUARD_DECLARE_MULTICAST_DELEGATE_OneParam(FOnDamageReceived, float);
 * VANGUARD_DECLARE_MULTICAST_DELEGATE_TwoParams(FOnItemPickedUp, int, const std::string&);
 */
#define VANGUARD_DECLARE_MULTICAST_DELEGATE(DelegateName) \
    using DelegateName = Vanguard::core::MulticastDelegate<>

#define VANGUARD_DECLARE_MULTICAST_DELEGATE_OneParam(DelegateName, Param1Type) \
    using DelegateName = Vanguard::core::MulticastDelegate<Param1Type>

#define VANGUARD_DECLARE_MULTICAST_DELEGATE_TwoParams(DelegateName, Param1Type, Param2Type) \
    using DelegateName = Vanguard::core::MulticastDelegate<Param1Type, Param2Type>

#define VANGUARD_DECLARE_MULTICAST_DELEGATE_ThreeParams(DelegateName, Param1Type, Param2Type, Param3Type) \
    using DelegateName = Vanguard::core::MulticastDelegate<Param1Type, Param2Type, Param3Type>

/**
 * @brief Macro to declare a single-cast delegate type
 */
#define VANGUARD_DECLARE_DELEGATE(DelegateName) \
    using DelegateName = Vanguard::core::Delegate<>

#define VANGUARD_DECLARE_DELEGATE_OneParam(DelegateName, Param1Type) \
    using DelegateName = Vanguard::core::Delegate<Param1Type>

#define VANGUARD_DECLARE_DELEGATE_TwoParams(DelegateName, Param1Type, Param2Type) \
    using DelegateName = Vanguard::core::Delegate<Param1Type, Param2Type>
