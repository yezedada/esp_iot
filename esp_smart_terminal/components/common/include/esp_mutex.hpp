#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace esp {
class Mutex {
public:
    enum class Type {
        Normal,
        Recursive
    };

    explicit Mutex(Type type = Type::Normal)
        : type_(type)
    {
        if (type_ == Type::Recursive) {
            mtx_ = xSemaphoreCreateRecursiveMutex();
        } else {
            mtx_ = xSemaphoreCreateMutex();
        }
        assert(mtx_ && "Mutex create failed");
    }

    ~Mutex() {
        if (mtx_) {
            vSemaphoreDelete(mtx_);
        }
    }

    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;

    bool lock(TickType_t ticks = portMAX_DELAY) {
        if (type_ == Type::Recursive) {
            return xSemaphoreTakeRecursive(mtx_, ticks) == pdTRUE;
        } else {
            return xSemaphoreTake(mtx_, ticks) == pdTRUE;
        }
    }

    void unlock() {
        if (type_ == Type::Recursive) {
            xSemaphoreGiveRecursive(mtx_);
        } else {
            xSemaphoreGive(mtx_);
        }
    }

    SemaphoreHandle_t native() const { return mtx_; }

private:
    SemaphoreHandle_t mtx_;
    Type type_;
};

class LockGuard {
public:
    explicit LockGuard(Mutex& m)
        : m_(m), locked_(false)
    {
        lock(); // 默认阻塞
    }

    LockGuard(Mutex& m, TickType_t ticks)
        : m_(m), locked_(false)
    {
        lock(ticks);
    }

    ~LockGuard() {
        if (locked_) {
            m_.unlock();
        }
    }

    // 禁止拷贝
    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;

    // 支持移动
    LockGuard(LockGuard&& other) noexcept
        : m_(other.m_), locked_(other.locked_)
    {
        other.locked_ = false;
    }

    // 加锁（支持超时）
    bool lock(TickType_t ticks = portMAX_DELAY) {
        if (!locked_) {
            locked_ = m_.lock(ticks);
        }
        return locked_;
    }

    // 尝试立即加锁
    bool try_lock() {
        return lock(0);
    }

    // 手动解锁
    void unlock() {
        if (locked_) {
            m_.unlock();
            locked_ = false;
        }
    }

    bool owns_lock() const {
        return locked_;
    }

private:
    Mutex& m_;
    bool locked_;
};
}