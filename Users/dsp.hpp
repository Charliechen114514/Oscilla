/**
******************************************************************************
* @file    dsp.hpp
* @brief   数字信号处理
* @author  透小犹
* @date    2023-12-2
******************************************************************************
* @interface
* 设计理念
* 本文件中的所有类, 均为模板类, 且都只支持默认构造
* 本着"空间换时间"的原则, 本文件中的所有类, 都会在set()函数中分配内存, 且只会分配一次
*
* 通用接口定义
* 本文件中定义的类, 几乎都有以下接口
* resize 设置接口: 用于初始化, 也可用于更改参数, 为了保证效率, 请避免多次调用
* clear 清除接口: 用于清除内存, 也可用于重置参数
*
* 类定义
* 离散傅里叶变换类
* class dft<T = double>		// 离散傅里叶变换
* class rdft<T = double>	// 实数离散傅里叶变换
* class fft<T = double>		// 快速傅里叶变换
* class rfft<T = double>	// 快速实数傅里叶变换
* 离散傅里叶变换类, 有以下专用接口
* transform(xn) xn--DFT-->xk
* transform(xn, xk) xn--DFT-->xk
*
* 循环卷积类
* class circular_conv<T = double>	// 循环卷积
* 循环卷积类, 有以下专用接口
* conv(xn1, xn2, xn) xn1*xn2-->xn
******************************************************************************
*/

#ifndef DSP_HPP
#define DSP_HPP

#include "complex.hpp"
#include "matrix.hpp"
#include "sliding_window.hpp"

#include <initializer_list>
#include <memory>

#ifndef PI
#define PI 3.141592653589793238462643383279502884197169399375105820974944592307816406286
#endif

namespace ocean {

// ----------离散傅里叶变换----------

// 离散傅里叶变换
    template<class T = double>
    class dft {
    public:
        using size_type = size_t;

        dft() : N(0), Inverse(false) {}

        void set(size_type N, bool inv = false) {
            if (N == this->N && inv == Inverse)
                return;
            F.reshape(N, N);
            this->N = N;
            Inverse = inv;
            if (Inverse) {
                for (size_type k = 0; k < N; ++k)
                    for (size_type n = 0; n < N; ++n)
                        F(k, n) = {cos(2 * PI * k * n / N), sin(2 * PI * k * n / N)};
            } else {
                for (size_type k = 0; k < N; ++k)
                    for (size_type n = 0; n < N; ++n)
                        F(k, n) = {cos(2 * PI * k * n / N), -sin(2 * PI * k * n / N)};
            }
        }

        void transform(complex<T> *xn) {
            matrix<complex<T>> xn_(N, 1);
            for (size_type i = 0; i < N; ++i)
                xn_[i] = xn[i];
            auto xk = F * xn_;
            if (Inverse)
                xk /= N;
            for (size_type i = 0; i < N; ++i)
                xn[i] = xk[i];
        }

        void transform(complex<T> *xn, complex<T> *xk) {
            matrix<complex<T>> xn_(N, 1);
            for (size_type i = 0; i < N; ++i)
                xn_[i] = xn[i];
            auto xk_ = F * xn_;
            if (Inverse)
                xk_ /= F.col();
            for (size_type i = 0; i < F.row(); ++i)
                xk[i] = xk_[i];
        }

        void clear() {
            N = 0;
            Inverse = false;
            F.clear();
        }

    protected:
        size_type N;
        bool Inverse;

    protected:
        matrix<complex<T>> F;
    };

// 实数离散傅里叶变换
    template<class T = double>
    class rdft {
    public:
        using size_type = size_t;

        void set(size_type N) {
            if (N == this->N)
                return;
            F.reshape((N >> 1) + 1, N);
            this->N = N;
            for (size_type k = 0; k < (N >> 1) + 1; ++k)
                for (size_type n = 0; n < N; ++n)
                    F(k, n) = {cos(2 * PI * k * n / N), -sin(2 * PI * k * n / N)};
        }

        template<class U>
        void transform(const U &xn, complex<T> *xk) {
            matrix<complex<T>> xn_(N, 1);
            for (size_type i = 0; i < N; ++i)
                xn_[i] = {xn[i], 0};
            auto xk_ = F * xn_;
            for (size_type i = 0; i < F.row(); ++i)
                xk[i] = xk_[i];
            for (size_type i = F.row(); i < N; ++i)
                xk[i] = xk_[N - i].conj();
        }

        void clear() {
            N = 0;
            F.clear();
        }

    protected:
        size_type N;

    private:
        matrix<complex<T>> F;
    };

// 快速傅里叶变换
    template<class T = double>
    class fft : public dft<T> {
    public:
        using size_type = size_t;

        fft() : lbN(0) {}

        void set(size_type N, bool inv = false) {
            // assert(N > 0);
            if (N == this->N && inv == this->Inverse)
                return;
            if (N & (N - 1)) {
                dft<T>::set(N, inv);
                return;
            }
            size_t i;
            if (this->N != N) {
                rev = std::make_unique<size_type[]>(N);
                WN = std::make_unique<complex<T>[]>(N >> 1);
            }
            this->N = N;
            this->Inverse = inv;
            lbN = 0;
            while (N >>= 1)
                ++lbN;
            N = 1 << lbN;
            rev[0] = 0;
            double theta = -2.0 * PI / N;
            --lbN;
            for (i = 0; i < N; i++)
                rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << lbN);
            ++lbN;
            N >>= 1;
            if (inv)
                theta = -theta;
            for (i = 0; i < N; i++)
                WN[i] = ocean::make_complex<T>(1.0, i * theta);
        }

        void transform(complex<T> *xn) {
            if (this->N & (this->N - 1)) {
                dft<T>::transform(xn);
                return;
            }
            size_t i, j, k;
            complex<T> A, B;
            for (i = 0; i < this->N; ++i)
                if (i < rev[i])
                    std::swap(xn[i], xn[rev[i]]);
            for (i = 1; i < this->N; i <<= 1)
                for (j = 0; j < this->N; j += (i << 1)) {
                    this->N >>= 1;
                    for (k = 0; k < i; ++k) {
                        /* 蝶形运算 */
                        A = xn[j + k];
                        B = xn[i + j + k] * WN[k * this->N / i];
                        xn[j + k] = A + B;
                        xn[i + j + k] = A - B;
                    }
                    this->N <<= 1;
                }
            if (this->Inverse)
                for (i = 0; i < this->N; i++)
                    xn[i] /= this->N;
        }

        void transform(complex<T> *xn, complex<T> *XK) {
            if (this->N & (this->N - 1)) {
                dft<T>::transform(xn, XK);
                return;
            }
            size_t i, j, k;
            complex<T> A, B;
            if (xn == XK) {
                transform(xn);
                return;
            }
            for (i = 0; i < this->N; ++i)
                XK[i] = xn[rev[i]];
            for (i = 1; i < this->N; i <<= 1)
                for (j = 0; j < this->N; j += (i << 1)) {
                    this->N >>= 1;
                    for (k = 0; k < i; ++k) {
                        /* 蝶形运算 */
                        A = XK[j + k];
                        B = XK[i + j + k] * WN[k * this->N / i];
                        XK[j + k] = A + B;
                        XK[i + j + k] = A - B;
                    }
                    this->N <<= 1;
                }
            if (this->Inverse)
                for (i = 0; i < this->N; i++)
                    XK[i] /= this->N;
        }

        void clear() {
            dft<T>::clear();
            WN.reset();
            rev.reset();
            lbN = 0;
        }

    protected:
        std::unique_ptr<complex<T>[]> WN;
        std::unique_ptr<size_type[]> rev;
        size_type lbN;
    };

// 快速实数傅里叶变换
    template<class T = double>
    class rfft : public rdft<T> {
    public:
        using size_type = size_t;

        void set(size_type N) {
            if (N == this->N)
                return;
            if (N & (N - 1)) {
                rdft<T>::set(N);
                return;
            }
            size_t i;
            N >>= 1;
            this->N = N;
            fft_.set(N, false);
            W2N = std::make_unique<complex<T>[]>(N);
            auto theta = -PI / N;
            for (i = 0; i < N; i++)
                W2N[i] = make_complex<T>(1, i * theta);
        }

        template<class U>
        void transform(const U &xn, complex<T> *XK) {
            if (this->N & (this->N - 1)) {
                rdft<T>::transform(xn, XK);
                return;
            }
            size_t i;
            for (i = 0; i < this->N; i++) {
                XK[i].Re = xn[i << 1];
                XK[i].Im = xn[(i << 1) + 1];
            }
            fft_.transform(XK);
            XK[this->N] = XK[0];
            /* X2(k) - 共轭反对称分量 */
            for (i = 0; i < this->N; i++)
                XK[i + this->N] = (XK[i] - XK[this->N - i].conj()) / 2;
            /* X1(k) - 共轭对称分量 */
            complex<T> z(0, 1);
            for (i = 0; i < this->N; i++) {
                XK[i] -= XK[i + this->N];
                XK[i + this->N] /= z;
            }
            /* X(k) = X1(k) + Wn(k)X2(k) */
            for (i = 0; i < this->N; i++)
                XK[i] += XK[i + this->N] * W2N[i];
            XK[this->N] = XK[0] - XK[this->N] * 2;
            /* X(2N-k) == X(k).conj() */
            for (i = 1; i < this->N; i++)
                XK[(this->N << 1) - i] = XK[i].conj();
        }

        void clear() {
            rdft<T>::clear();
            fft_.clear();
            W2N.reset();
        }

    private:
        fft<T> fft_;
        std::unique_ptr<complex<T>[]> W2N;
    };

// ----------循环卷积----------

    template<class T = double>
    class circular_conv {
    public:
        using size_type = size_t;

        circular_conv() : N(0), p(nullptr) {}

        void set(size_type N) {
            if (N == this->N)
                return;

            this->N = N;
            p.reset();

            if (N & (N - 1))
                return;

            p = std::make_unique<InnerTypeDef>();
            p->fft_.set(N);
            p->ifft_.set(N, true);
            p->xk1 = std::make_unique<complex<T>[]>(N);
            p->xk2 = std::make_unique<complex<T>[]>(N);
        }

        void clear() {
            N = 0;
            p.reset();
        }

        void conv(complex<T> *xn1, complex<T> *xn2, complex<T> *xn) {
            if (p == nullptr) {
                // 暴力卷积 O(n^2)
                for (size_type n = 0; n < N; ++n) {
                    xn[n] = 0;
                    for (size_type m = 0; m < N; ++m)
                        xn[n] = xn[n] + xn1[m] * xn2[(N + n - m) % N];
                }
                return;
            }
            // 快速卷积 O(nlogn)
            p->fft_.transform(xn1, p->xk1.get());
            p->fft_.transform(xn2, p->xk2.get());
            for (size_type i = 0; i < N; ++i)
                p->xk1[i] = p->xk1[i] * p->xk2[i];
            p->ifft_.transform(p->xk1.get(), xn);
        }

    private:
        size_type N;// 卷积长度

        // 循环卷积定理
        struct InnerTypeDef {
            fft<T> fft_, ifft_;
            std::unique_ptr<complex<T>[]> xk1, xk2;
        };
        std::unique_ptr<InnerTypeDef> p;
    };

// ----------数字滤波器----------

// 滤波器类型
    enum OFilterType {
        OFilterType_None,    // 无滤波器
        OFilterType_LowPass, // 低通滤波器
        OFilterType_HighPass,// 高通滤波器
        OFilterType_BandPass,// 带通滤波器
        OFilterType_BandStop,// 带阻滤波器
        OFilterType_AllPass, // 全通滤波器
        OFilterType_Unknow   // 未知滤波器
    };

// 滤波器基类
    template<typename T = double>
    class ODigitalFilter {
    protected:
        sliding_window<T> X;// 输入数据窗口
        OFilterType Type;   // 滤波器类型
        T yn;               // 滤波器输出
        bool is_filterered; // 是否已经滤波

        virtual void filter() = 0;

    public:
        using size_type = size_t;

        ODigitalFilter() : Type(OFilterType_None), is_filterered(false) {}

        explicit ODigitalFilter(size_type len, OFilterType type = OFilterType_LowPass, const T &init = 0)
                : X(len), Type(type), is_filterered(false) {
            X.fill(init);
        }

        virtual ~ODigitalFilter() = default;

        [[nodiscard]] size_type length() const { return X.length(); }

        [[nodiscard]] OFilterType type() const { return Type; }

        // 重置滤波器长度
        virtual void resize(size_type len) {
            X.resize(len);
            is_filterered = false;
        }

        // 填充数据
        virtual void fill(T const &val) {
            X.fill(val);
            is_filterered = false;
        }

        // 添加数据
        virtual void push(T const &val) {
            X.push_back(val);
            is_filterered = false;
        }

        // 获取滤波器输出
        virtual T get() {
            if (!is_filterered) {
                filter();
                is_filterered = true;
            }
            return yn;
        }
    };

// 卷积滤波器
    template<typename T = double>
    class OConvFilter : public ODigitalFilter<T> {
    public:
        using size_type = size_t;

    protected:
        // yn(n) = sum<0~M-1>(b(i)*x(n-i)) - sum<1~N-1>(a(i)*yn(n-i))
        sliding_window<T> Y;    // 输出数据窗口
        std::unique_ptr<T[]> A, B;// 滤波器系数

        void filter() override {
            auto &X = this->X;  // 滤波器输入
            auto M = X.length();// 滤波器长度
            auto N = Y.length();// 差分方程阶数
            auto &yn = this->yn;// 滤波器输出
            yn = 0;
            for (size_type i = 0; i < M; ++i)
                yn = yn + B[i] * X[M - i - 1];
            for (size_type i = 0; i < N; ++i)
                yn = yn - A[i] * Y[N - i - 1];
        }

    public:
        OConvFilter() = default;

        explicit OConvFilter(size_type len, OFilterType type = OFilterType_LowPass, const T &init = 0)
                : ODigitalFilter<T>(len, type, init), Y(len), B(std::make_unique<T[]>(len)) {}

        OConvFilter(size_type len, size_type order, OFilterType type = OFilterType_LowPass, const T &init = 0)
                : ODigitalFilter<T>(len, type, init), Y(order), A(std::make_unique<T[]>(order)),
                  B(std::make_unique<T[]>(len)) {}

        // 设置滤波器差分方程系数
        // a[i]对应y(n-i)的系数
        // sizeof(a) == length()
        void seta(const T *a) {
            auto N = Y.length();
            for (size_type i = 0; i < N; ++i)
                A[i] = a[i];
        }

        void seta(std::initializer_list<T> a) {
            size_type i = 0;
            for (auto &val: a)
                A[i++] = val;
        }

        // b[i]对应x(n-i)的系数
        // sizeof(b) == order()
        void setb(const T *b) {
            auto M = this->length();
            for (size_type i = 0; i < M; ++i)
                B[i] = b[i];
        }

        void setb(std::initializer_list<T> b) {
            size_type i = 0;
            for (auto &val: b)
                B[i++] = val;
        }

        [[nodiscard]] size_type order() const { return Y.length(); }

        // 重置滤波器长度
        void resize(size_type len) override {
            resize(len, 0);
        }

        void resize(size_type len, size_type order) {
            if (order != Y.length()) {
                Y.resize(order);
                A = std::make_unique<T[]>(order);
            }
            if (len != this->length()) {
                ODigitalFilter<T>::resize(len);
                B = std::make_unique<T[]>(len);
            }
        }

        // 填充数据
        void fill(T const &val) override {
            ODigitalFilter<T>::fill(val);
            Y.fill(val);
        }

        // 添加数据
        void push(T const &val) override {
            ODigitalFilter<T>::push(val);
            filter();
            Y.push_back(this->yn);
            this->is_filterered = true;
        }
    };

}// namespace ocean

#endif// DSP_HPP
