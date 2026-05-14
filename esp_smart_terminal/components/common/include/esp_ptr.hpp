#pragma once

#include <memory>
#include <esp_heap_caps.h>

namespace esp {

// =============================
// 基础 Deleter
// =============================

template<typename T>
struct HeapCapsDeleter {
    void operator()(T* p) const {
        if (p) heap_caps_free(p);
    }
};

// =============================
// unique_ptr 类型
// =============================

template<typename T>
using Ptr = std::unique_ptr<T, HeapCapsDeleter<T>>;


// =============================
// PSRAM 分配
// =============================

template<typename T>
Ptr<T> make_psram(size_t count = 1)
{
    void* mem = heap_caps_malloc(
        sizeof(T) * count,
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    return Ptr<T>(static_cast<T*>(mem));
}


// =============================
// 内部 RAM（高速）
// =============================

template<typename T>
Ptr<T> make_internal(size_t count = 1)
{
    void* mem = heap_caps_malloc(
        sizeof(T) * count,
        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    return Ptr<T>(static_cast<T*>(mem));
}


// =============================
// DMA RAM
// I2S / SPI / LCD
// =============================

template<typename T>
Ptr<T> make_dma(size_t count = 1)
{
    void* mem = heap_caps_malloc(
        sizeof(T) * count,
        MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);

    return Ptr<T>(static_cast<T*>(mem));
}


// =============================
// 普通 heap（fallback）
// =============================

template<typename T>
Ptr<T> make_default(size_t count = 1)
{
    void* mem = heap_caps_malloc(
        sizeof(T) * count,
        MALLOC_CAP_8BIT);

    return Ptr<T>(static_cast<T*>(mem));
}


// =============================
// 带清零版本
// =============================

template<typename T>
Ptr<T> make_psram_zero(size_t count)
{
    void* mem = heap_caps_calloc(
        count,
        sizeof(T),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    return Ptr<T>(static_cast<T*>(mem));
}

template<typename T>
Ptr<T> make_internal_zero(size_t count)
{
    void* mem = heap_caps_calloc(
        count,
        sizeof(T),
        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    return Ptr<T>(static_cast<T*>(mem));
}


// =============================
// malloc + 自动 fallback
// 优先内部RAM → PSRAM
// =============================

template<typename T>
Ptr<T> make_prefer_internal(size_t count)
{
    void* mem = heap_caps_malloc(
        sizeof(T) * count,
        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    if (!mem)
    {
        mem = heap_caps_malloc(
            sizeof(T) * count,
            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }

    return Ptr<T>(static_cast<T*>(mem));
}


// =============================
// 判断是否分配成功
// =============================

template<typename T>
bool valid(const Ptr<T>& p)
{
    return p.get() != nullptr;
}

}