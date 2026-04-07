/**
 * @file    ring_buffer.hpp
 * @brief   固定大小循环缓冲区 / 滑动窗口
 * @author  Oscilla
 * @date    2026-04-07
 */

#pragma once

#include <cstddef>
#include <memory>
#include <utility>

namespace oscilla::math {

/**
 * @brief 固定容量的循环缓冲区，支持前后插入/删除，满时自动覆盖最旧元素。
 *
 * @tparam T 元素类型
 */
template <class T>
class RingBuffer {
public:
    using size_type = std::size_t;

    // ------------------------------------------------------------
    // Construction
    // ------------------------------------------------------------
    RingBuffer() : offset_(0), size_(0), capacity_(0), data_(nullptr) {}

    explicit RingBuffer(size_type capacity)
        : offset_(0), size_(0), capacity_(capacity),
          data_(std::make_unique<T[]>(capacity)) {}

    RingBuffer(const RingBuffer& rhs)
        : offset_(0), size_(rhs.size_), capacity_(rhs.capacity_),
          data_(std::make_unique<T[]>(rhs.capacity_)) {
        for (size_type i = 0; i < size_; ++i)
            data_[i] = rhs[i];
    }

    RingBuffer(RingBuffer&& rhs) noexcept
        : offset_(rhs.offset_), size_(rhs.size_), capacity_(rhs.capacity_),
          data_(std::move(rhs.data_)) {
        rhs.offset_ = 0;
        rhs.size_ = 0;
        rhs.capacity_ = 0;
    }

    RingBuffer& operator=(const RingBuffer& rhs) {
        if (this != &rhs) {
            offset_ = 0;
            size_ = rhs.size_;
            if (capacity_ != rhs.capacity_) {
                capacity_ = rhs.capacity_;
                data_ = std::make_unique<T[]>(capacity_);
            }
            for (size_type i = 0; i < size_; ++i)
                data_[i] = rhs[i];
        }
        return *this;
    }

    RingBuffer& operator=(RingBuffer&& rhs) noexcept {
        if (this != &rhs) {
            offset_ = rhs.offset_;
            size_ = rhs.size_;
            capacity_ = rhs.capacity_;
            data_ = std::move(rhs.data_);
            rhs.offset_ = 0;
            rhs.size_ = 0;
            rhs.capacity_ = 0;
        }
        return *this;
    }

    // ------------------------------------------------------------
    // Accessors
    // ------------------------------------------------------------
    [[nodiscard]] T* data() const { return data_.get(); }
    [[nodiscard]] size_type size() const { return size_; }
    [[nodiscard]] size_type capacity() const { return capacity_; }
    [[nodiscard]] bool empty() const { return size_ == 0; }

    T& front() { return data_[offset_]; }
    const T& front() const { return data_[offset_]; }

    T& back() { return data_[(offset_ + size_ - 1) % capacity_]; }
    const T& back() const { return data_[(offset_ + size_ - 1) % capacity_]; }

    T& operator[](size_type idx) { return data_[(offset_ + idx) % capacity_]; }
    const T& operator[](size_type idx) const { return data_[(offset_ + idx) % capacity_]; }

    // ------------------------------------------------------------
    // Modifiers
    // ------------------------------------------------------------
    void push_back(const T& val) {
        if (capacity_ == 0) return;
        if (size_ == capacity_) {
            data_[offset_] = val;
            offset_ = (offset_ + 1) % capacity_;
        } else {
            data_[(offset_ + size_) % capacity_] = val;
            ++size_;
        }
    }

    void push_front(const T& val) {
        if (capacity_ == 0) return;
        offset_ = (offset_ + capacity_ - 1) % capacity_;
        data_[offset_] = val;
        if (size_ < capacity_) ++size_;
    }

    void pop_back() {
        if (size_ == 0) return;
        --size_;
    }

    void pop_front() {
        if (size_ == 0) return;
        offset_ = (offset_ + 1) % capacity_;
        --size_;
    }

    void clear() { size_ = 0; }

    void resize(size_type new_capacity) {
        if (capacity_ == new_capacity) return;
        data_ = std::make_unique<T[]>(new_capacity);
        offset_ = 0;
        size_ = 0;
        capacity_ = new_capacity;
    }

    void fill(const T& val) {
        for (size_type i = 0; i < capacity_; ++i)
            data_[i] = val;
        size_ = capacity_;
    }

    // ------------------------------------------------------------
    // Stream operators
    // ------------------------------------------------------------
    void operator<<(const T& val) { push_back(val); }

    RingBuffer& operator<<(RingBuffer& rhs) {
        if (this != &rhs) {
            push_back(rhs.front());
            rhs.pop_front();
        }
        return rhs;
    }

    RingBuffer& operator>>(RingBuffer& rhs) {
        if (this != &rhs) {
            rhs.push_front(back());
            pop_back();
        }
        return rhs;
    }

private:
    std::unique_ptr<T[]> data_;
    size_type offset_;
    size_type size_;
    size_type capacity_;
};

} // namespace oscilla::math
