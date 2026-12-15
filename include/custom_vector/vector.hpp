#pragma once

#include <cstddef>
#include <new>
#include <memory>

namespace cv {

template <typename T>
class Vector {
public: 
    constexpr Vector() noexcept = default;

    ~Vector() noexcept {
        clear_elements();
        deallocate(data_, capacity_);
    }

    Vector(const Vector&) = delete;
    Vector& operator=(const Vector&) = delete;
    Vector(Vector&&) = delete;
    Vector& operator=(Vector&&) = delete;

    void push_back(const T& value) {
        if (data_ == nullptr) {
            capacity_ = 4;
            data_ = allocate(capacity_);
        }
        std::construct_at(data_ + size_, value);
        ++size_;
    }

    void pop_back() noexcept {
        --size_;
        std::destroy_at(data_ + size_);
    }

    [[nodiscard]] T& operator[](std::size_t index) noexcept {
        return data_[index];
    }

    [[nodiscard]] const T& operator[](std::size_t index) const noexcept {
        return data_[index];
    }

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

    void clear_elements() noexcept {
        for (std::size_t i = 0; i < size_; ++i) {
            std::destroy_at(data_ + i);
        }
        size_ = 0;
    }
};

}