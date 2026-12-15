#pragma once

#include <cstddef>

namespace cv {

template <typename T>
class Vector {
public: 
    constexpr Vector() noexcept = default;

    ~Vector() noexcept {
        deallocate(data_, capacity_);
    }

    Vector(const Vector&) = delete;
    Vector& operator=(const Vector&) = delete;
    Vector(Vector&&) = delete;
    Vector& operator=(Vector&&) = delete;

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
private:
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    static T* allocate(std::size_t cap) {
        if (cap == 0) {
            return nullptr;
        }

        return static_cast<T*>(
            ::operator new(cap * sizeof(T), std::align_val_t{alignof(T)})
        );
    }

    static void deallocate(T* ptr, std::size_t cap) noexcept {
        if (ptr != nullptr) {
            ::operator delete(ptr, cap * sizeof(T), std::align_val_t{alignof(T)});
        }
    }
};
}