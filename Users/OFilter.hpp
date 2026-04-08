#ifndef OFILTER_HPP_
#define OFILTER_HPP_

#include "dsp.hpp"

#include <cmath>
#include <deque>

namespace ocean {

    template<class T = double>
    class ONoneFilter : public ODigitalFilter<T> {
    public:
        using size_type = size_t;

        ONoneFilter() : ODigitalFilter<T>(1, OFilterType_None) {}

    protected:
        void filter() override {
            this->yn = this->X[0];
        }
    };

    template<class T = double>
    class OButterworthFilter : public OConvFilter<T> {
    public:
        using size_type = size_t;
        using float_type = double;

        OButterworthFilter() : OConvFilter<T>(N + 1, N) {}
        explicit OButterworthFilter(double wc) : OConvFilter<T>(N + 1, N) { set(wc); }

        // wc: 截止频率
        void set(double wc) {
            // assert 0 < wc < 1
            if (wc <= 0.1) {
                OConvFilter<T>::seta(A1);
                OConvFilter<T>::setb(B1);
            } else if (wc <= 0.2) {
                OConvFilter<T>::seta(A2);
                OConvFilter<T>::setb(B2);
            } else if (wc <= 0.3) {
                OConvFilter<T>::seta(A3);
                OConvFilter<T>::setb(B3);
            } else if (wc <= 0.4) {
                OConvFilter<T>::seta(A4);
                OConvFilter<T>::setb(B4);
            } else if (wc <= 0.5) {
                OConvFilter<T>::seta(A5);
                OConvFilter<T>::setb(B5);
            } else if (wc <= 0.6) {
                OConvFilter<T>::seta(A6);
                OConvFilter<T>::setb(B6);
            } else if (wc <= 0.7) {
                OConvFilter<T>::seta(A7);
                OConvFilter<T>::setb(B7);
            } else if (wc <= 0.8) {
                OConvFilter<T>::seta(A8);
                OConvFilter<T>::setb(B8);
            } else {
                OConvFilter<T>::seta(A9);
                OConvFilter<T>::setb(B9);
            }
        }

    private:
        constexpr static size_type N = 4;
        constexpr static float_type A1[] = {-3.180639, 3.861194, -2.112155, 0.438265};
        constexpr static float_type B1[] = {0.000417, 0.001666, 0.002500, 0.001666, 0.000417};
        constexpr static float_type A2[] = {-2.369513, 2.313988, -1.054665, 0.187379};
        constexpr static float_type B2[] = {0.004824, 0.019297, 0.028946, 0.019297, 0.004824};
        constexpr static float_type A3[] = {-1.570399, 1.275613, -0.484403, 0.076197};
        constexpr static float_type B3[] = {0.018563, 0.074252, 0.111378, 0.074252, 0.018563};
        constexpr static float_type A4[] = {-0.782095, 0.679979, -0.182676, 0.030119};
        constexpr static float_type B4[] = {0.046583, 0.186332, 0.279497, 0.186332, 0.046583};
        constexpr static float_type A5[] = {0.000000, 0.486029, 0.000000, 0.017665};
        constexpr static float_type B5[] = {0.093981, 0.375923, 0.563885, 0.375923, 0.093981};
        constexpr static float_type A6[] = {0.782095, 0.679979, 0.182676, 0.030119};
        constexpr static float_type B6[] = {0.167179, 0.668717, 1.003076, 0.668717, 0.167179};
        constexpr static float_type A7[] = {1.570399, 1.275613, 0.484403, 0.076197};
        constexpr static float_type B7[] = {1.570399, 1.275613, 0.484403, 0.076197};
        constexpr static float_type A8[] = {2.369513, 2.313988, 1.054665, 0.187379};
        constexpr static float_type B8[] = {0.432847, 1.731387, 2.597080, 1.731387, 0.432847};
        constexpr static float_type A9[] = {3.180639, 3.861194, 2.112155, 0.438265};
        constexpr static float_type B9[] = {0.662016, 2.648063, 3.972095, 2.648063, 0.662016};
    };

    template<class T = double>
    class OKalmanFilter : public ODigitalFilter<T> {
    protected:
        void filter() override {
            auto &C = this->X;
            // 预测
            auto Ck_ = 2 * C[1] - C[0];    // 先验估计
            auto Ck = Ck_ + Q * (Zk - Ck_);// 后验估计
            // 更新
            this->yn = Ck;      // 滤波器输出
            auto ek_ = Zk - Ck_;// 先验误差
            ek_ *= ek_;         // 先验误差的平方
            sum_ek_2 -= ek_2.front();
            ek_2.pop_front();
            sum_ek_2 += ek_;
            ek_2.push_back(ek_);
            auto Dek_ = sum_ek_2 / ek_2.length();// 先验误差的方差
            Q = Dek_ / (Dek_ + deltaB);          // Kalman增益
        }

    public:
        using size_type = size_t;

        OKalmanFilter() : ODigitalFilter<T>(2) {}
        explicit OKalmanFilter(T deltaB, size_type length = 10) : ODigitalFilter<T>(2) { set(deltaB, length); }

        // deltaB: 仪器误差
        // length: 先验误差的计算长度
        void set(T deltaB, size_type length = 10) {
            Q = 1;
            deltaB *= deltaB;
            this->deltaB = deltaB;
            ek_2.resize(length);
            sum_ek_2 = 0;
        }

        // 重置滤波器长度
        void resize(size_type len) override {
            ek_2.resize(len);
            sum_ek_2 = 0;
        }
        // 填充数据
        void fill(T const &val) override {
            ODigitalFilter<T>::fill(val);
            Q = 1;
            Zk = val;
            ek_2.fill(0);
            sum_ek_2 = 0;
        }
        // 添加数据
        void push(T const &val) override {
            Zk = val;
            this->is_filterered = false;
            if (ek_2.size() != ek_2.length())
                ek_2.fill(val);
        }

    private:
        T Q;     // Kalman增益
        T Zk;    // 测量值
        T deltaB;// 仪器误差

        sliding_window<T> ek_2;
        T sum_ek_2;
    };

    template<class T = double>
    class OOKalmanFilter : public ODigitalFilter<T> {
    protected:
        void filter() override {
            auto &C = this->X;
            // 预测
            auto Ck_ = butterworthFilter.get();// 先验估计
            auto Ck = Ck_ + Q * (Zk - Ck_);    // 后验估计
            // 更新
            this->yn = Ck;      // 滤波器输出
            auto ek_ = Zk - Ck_;// 先验误差
            ek_ *= ek_;         // 先验误差的平方
            sum_ek_2 -= ek_2.front();
            ek_2.pop_front();
            sum_ek_2 += ek_;
            ek_2.push_back(ek_);
            auto Dek_ = sum_ek_2 / ek_2.length();// 先验误差的方差
            Q = Dek_ / (Dek_ + deltaB);          // Kalman增益
        }

    public:
        using size_type = size_t;

        OOKalmanFilter(T deltaB, double wc, size_type length = 10) : ODigitalFilter<T>(2) { set(deltaB, wc, length); }

        // deltaB: 仪器误差
        // wc: 数字截止频率
        // length: 先验误差的计算长度
        void set(T deltaB, double wc, size_type length = 10) {
            Q = 1;
            deltaB *= deltaB;
            this->deltaB = deltaB;
            ek_2.resize(length);
            sum_ek_2 = 0;
            butterworthFilter.set(wc);
        }

        // 重置滤波器长度
        void resize(size_type len) override {
            ek_2.resize(len);
            sum_ek_2 = 0;
        }
        // 填充数据
        void fill(T const &val) override {
            ODigitalFilter<T>::fill(val);
            Q = 1;
            Zk = val;
            ek_2.fill(0);
            sum_ek_2 = 0;
            butterworthFilter.fill(val);
        }
        // 添加数据
        void push(T const &val) override {
            Zk = val;
            this->is_filterered = false;
            butterworthFilter.push(val);
            if (ek_2.size() != ek_2.length()) {
                ek_2.fill(val);
                butterworthFilter.fill(val);
            }
        }

    private:
        T Q;     // Kalman增益
        T Zk;    // 测量值
        T deltaB;// 仪器误差
        OButterworthFilter<T> butterworthFilter;

        sliding_window<T> ek_2;
        T sum_ek_2;
    };

}// namespace ocean

#endif// OFILTER_HPP_
