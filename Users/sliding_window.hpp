/**
******************************************************************************
* @file    sliding_window.hpp
* @brief   滑动窗口
* @author  透小犹
* @date    2023-3-7
******************************************************************************
* @interface
* class sliding_window
* {
*     sliding_window();
*     sliding_window(size_type Len);
*
*	  T *data() const;
*	  size_type size() const;
*	  size_type length() const;
*     bool empty() const;
*
*     T &back();
*     T &front();
*     T &operator[](size_type Idx);
*
*     void push_back(const T &Val);
*     void push_front(const T &Val);
*     void pop_back();
*     void pop_front();
*
*     void clear();
*     void resize(size_type Len);
*     void fill(const T &Val);
*
*	  void operator<<(const T &Val);
*     sliding_window<T> &operator<<(sliding_window<T> &Rhs);
*     sliding_window<T> &operator>>(sliding_window<T> &Rhs);
* };
******************************************************************************
*/

#ifndef SLIDING_WINDOW
#define SLIDING_WINDOW

#include <cstdint>
#include <utility>
#include <memory>

namespace ocean {

    template<class T>
    class sliding_window {
    public:
        using size_type = size_t;

        // 构造函数
        sliding_window() : Offset(0), Size(0), Len(0), Data(nullptr) {}

        explicit sliding_window(size_type Len) : Offset(0), Size(0), Len(Len), Data(std::make_unique<T[]>(Len)) {}

        // 拷贝控制
        sliding_window(const sliding_window<T> &Rhs)
                : Offset(0), Size(Rhs.Size), Len(Rhs.Len), Data(std::make_unique<T[]>(Len)) {
            for (size_type i = 0; i < Size; ++i)
                Data[i] = Rhs[i];
        }

        sliding_window(sliding_window<T> &&Rhs) noexcept
                : Offset(Rhs.Offset), Size(Rhs.Size), Len(Rhs.Len), Data(std::move(Rhs.Data)) {
            Rhs.Offset = 0;
            Rhs.Size = 0;
            Rhs.Len = 0;
        }

        sliding_window<T> &operator=(const sliding_window<T> &Rhs) {
            if (this != &Rhs) {
                Offset = 0;
                Size = Rhs.Size;
                if (Len != Rhs.Len) {
                    Len = Rhs.Len;
                    Data = std::make_unique<T[]>(Len);
                }
                for (size_type i = 0; i < Size; ++i)
                    Data[i] = Rhs[i];
            }
            return *this;
        }

        sliding_window<T> &operator=(sliding_window<T> &&Rhs) noexcept {
            if (this != &Rhs) {
                Offset = Rhs.Offset;
                Size = Rhs.Size;
                Len = Rhs.Len;
                Data = std::move(Rhs.Data);

                Rhs.Offset = 0;
                Rhs.Size = 0;
                Rhs.Len = 0;
            }
            return *this;
        }

        // 访问器
        [[nodiscard]] T *data() const { return Data.get(); }

        [[nodiscard]] size_type size() const { return Size; }

        [[nodiscard]] size_type length() const { return Len; }

        [[nodiscard]] bool empty() const { return Size == 0; }

        T &back() { return Data[(Offset + Size - 1) % Len]; }

        T &front() { return Data[Offset]; }

        T &operator[](size_type Idx) { return Data[(Offset + Idx) % Len]; }

        void push_back(const T &Val) {
            if (Size == Len) {// 窗口满
                Data[Offset] = Val;
                Offset = (Offset + 1) % Len;
            } else {// 窗口未满
                Data[(Offset + Size) % Len] = Val;
                ++Size;
            }
        }

        void push_front(const T &Val) {
            Offset = (Offset + Len - 1) % Len;
            Data[Offset] = Val;
            if (Size < Len)
                ++Size;
        }

        void pop_back() {
            if (Size == 0)
                return;
            --Size;
        }

        void pop_front() {
            if (Size == 0)
                return;
            Offset = (Offset + 1) % Len;
            --Size;
        }

        // 修改器
        void clear() { Size = 0; }

        void resize(size_type len) {
            if (Len == len)
                return;
            Data = std::make_unique<T[]>(len);
            Offset = 0;
            Size = 0;
            this->Len = len;
        }

        void fill(const T &Val) {
            for (size_type i = 0; i < Len; ++i)
                Data[i] = Val;
            Size = Len;
        }

        // 滑动窗口
        void operator<<(const T &Val) { push_back(Val); }

        sliding_window<T> &operator<<(sliding_window<T> &Rhs) {
            // assert !Rhs.empty()
            if (this != &Rhs) {
                push_back(Rhs.front());
                Rhs.pop_front();
            }
            return Rhs;
        }

        sliding_window<T> &operator>>(sliding_window<T> &Rhs) {
            // assert !empty()
            if (this != &Rhs) {
                Rhs.push_front(back());
                pop_back();
            }
            return Rhs;
        }

    private:
        std::unique_ptr<T[]> Data;
        size_type Offset;
        size_type Size;
        size_type Len;
    };

}// namespace ocean

#endif// SLIDING_WINDOW
