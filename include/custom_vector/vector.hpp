#pragma once

#include <cstddef>
#include <new>
#include <memory>
#include <utility>
#include <stdexcept>
#include <algorithm>
#include <initializer_list>

namespace cv {

template <typename T>
class Vector {
public: 
    using value_type = T;
    using size_type = std::size_t;
    using reference = T&;
    using const_reference = const T&;
    using rvalue_reference = T&&;
    using pointer = T*;
    using const_pointer = const T*;
    using iterator = T*;
    using const_iterator = const T*;

    constexpr Vector() noexcept = default;

    Vector(std::initializer_list<T> init) {
        if (init.size() == 0) {
            return;
        }
        data_ = allocate(init.size());
        capacity_ = init.size();

        try {
            for (const T& item : init) {
                std::construct_at(data_ + size_, item);
                ++size_;
            }
        } catch(...) {
            clear_elements();
            deallocate(data_, capacity_);
            data_ = nullptr;
            capacity_ = 0;
            throw;
        }
        
    }

    ~Vector() noexcept {
        clear_elements();
        deallocate(data_, capacity_);
    }

    Vector(const Vector& other) {
        if (other.size_ == 0) {
            return;
        } else {
            capacity_ = other.size_;
            data_ = allocate(other.size_);

            try {
                for (; size_ < other.size_; ++size_) {
                    std::construct_at(data_ + size_, other.data_[size_]);
                }
            } catch(...) {
                clear_elements();
                deallocate(data_, capacity_);
                data_ = nullptr;
                capacity_ = 0;
                throw;
            }
            
        }
    };

    Vector(Vector&& other) noexcept :
        data_(std::exchange(other.data_, nullptr)),
        size_(std::exchange(other.size_, 0)),
        capacity_(std::exchange(other.capacity_, 0)) {}

    Vector& operator=(Vector other) {
        swap(other);
        return *this;
    }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    friend void swap(Vector& lhs, Vector& rhs) noexcept {
        lhs.swap(rhs);
    }

    [[nodiscard]] friend bool operator==(const Vector& lhs, const Vector& rhs) {
        return lhs.size_ == rhs.size_ && std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    void reserve(size_type new_cap) {
        if (new_cap <= capacity_) {
            return;
        }
        reallocate(new_cap);
    }

    void shrink_to_fit() {
        if (size_ == capacity_) {
            return;
        }

        if (size_ == 0) {
            deallocate(data_, capacity_);
            data_ =  nullptr;
            capacity_ = 0;
            return;
        }
        reallocate(size_);
    }

    void clear() noexcept {
        clear_elements();
    }

    void push_back(const_reference value) {
        if (size_ == capacity_) {
            grow();
        }
        std::construct_at(data_ + size_, value);
        ++size_;
    }

    void push_back(rvalue_reference value) {
        if (size_ == capacity_) {
            grow();
        }

        std::construct_at(data_ + size_, std::move(value));
        ++size_;
    }

    template <typename... Args>
    reference emplace_back(Args&&... args) {
        if (size_ == capacity_) {
            grow();
        }

        pointer slot = data_ + size_;
        std::construct_at(slot, std::forward<Args>(args)...);
        ++size_;
        return *slot;
    }

    void pop_back() noexcept {
        --size_;
        std::destroy_at(data_ + size_);
    }

    [[nodiscard]] reference operator[](size_type index) noexcept {
        return data_[index];
    }

    [[nodiscard]] const_reference operator[](size_type index) const noexcept {
        return data_[index];
    }

    [[nodiscard]] reference at(size_type index) {
        if (index >= size_) {
            throw std::out_of_range("Vector::at: index out of range");
        }
        return data_[index];
    }

    [[nodiscard]] const_reference at(size_type index) const {
        if (index >= size_) {
            throw std::out_of_range("Vector::at: index out of range");
        }
        return data_[index];
    }

    [[nodiscard]] reference front() noexcept {
        return data_[0];
    }

    [[nodiscard]] const_reference front() const noexcept {
        return data_[0];
    }

    [[nodiscard]] reference back() noexcept {
        return data_[size_ - 1];
    }

    [[nodiscard]] const_reference back() const noexcept {
        return data_[size_ - 1];
    }

    [[nodiscard]] iterator begin() noexcept {
        return data_;
    }

    [[nodiscard]] const_iterator begin() const noexcept {
        return data_;
    }

    [[nodiscard]] const_iterator cbegin() const noexcept { 
        return data_;
    }

    [[nodiscard]] iterator end() noexcept {
        return data_ + size_;
    }

    [[nodiscard]] const_iterator end() const noexcept {
        return data_ + size_;
    }

    [[nodiscard]] const_iterator cend() const noexcept {
        return data_ + size_;
    }

    [[nodiscard]] pointer data() noexcept {
        return data_;
    }

    [[nodiscard]] const_pointer data() const noexcept {
        return data_;
    }

    [[nodiscard]] size_type size() const noexcept { 
        return size_; 
    }

    [[nodiscard]] size_type capacity() const noexcept { 
        return capacity_; 
    }

    [[nodiscard]] bool empty() const noexcept { 
        return size_ == 0; 
    }

private:
    pointer data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;

    static pointer allocate(size_type cap) {
        if (cap == 0) {
            return nullptr;
        }

        return static_cast<pointer>(
            ::operator new(cap * sizeof(T), std::align_val_t{alignof(T)})
        );
    }

    static void deallocate(pointer ptr, size_type cap) noexcept {
        if (ptr != nullptr) {
            ::operator delete(ptr, cap * sizeof(T), std::align_val_t{alignof(T)});
        }
    }

    void reallocate(size_type new_cap) {
        pointer new_data = allocate(new_cap);

        size_type constructed = 0;
        try {
            for (; constructed < size_; ++constructed) {
                std::construct_at(
                    new_data + constructed, 
                    std::move_if_noexcept(data_[constructed])
                );
            }
        } catch(...) {
            for (size_type i = 0; i < constructed; ++i) {
                std::destroy_at(new_data + i);
            }
            deallocate(new_data, new_cap);
            throw;
        }

        const size_type old_size = size_;
        clear_elements();
        deallocate(data_, capacity_);

        data_ = new_data;
        size_ = old_size;
        capacity_ = new_cap;
    }

    void clear_elements() noexcept {
        for (size_type i = 0; i < size_; ++i) {
            std::destroy_at(data_ + i);
        }
        size_ = 0;
    }

    void grow() {
        const size_type new_cap = (capacity_ == 0) ? 1 : capacity_ * 2;
        reallocate(new_cap);
    }
};

}