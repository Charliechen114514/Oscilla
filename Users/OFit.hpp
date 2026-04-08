/**
******************************************************************************
* @file    OFit.hpp
* @brief   曲线拟合
* @author  透小犹
* @date    2023-12-11
******************************************************************************
* @interface
* p = polyfit(x, y, n)
* yp = polyval(p, xp)
******************************************************************************
*/

#ifndef OFIT_HPP
#define OFIT_HPP

#include "matrix.hpp"

namespace ocean {

// 多项式拟合
    template<class T = double>
    matrix<T> polyfit(const matrix<T> &x, const matrix<T> &y, typename matrix<T>::size_type n) {
        // assert x.size() == y.size()
        // assert x, y is vector
        using size_type = typename matrix<T>::size_type;
        auto size = x.row();
        if (size == 1)
            size = x.col();
        matrix<T> A(n + 1, n + 1);
        auto Exn = matrix<T>::zeros(2 * n + 1, 1);
        auto b = matrix<T>::zeros(n + 1, 1);
        for (size_type j = 0; j < size; ++j) {
            T xn = 1;
            for (size_type i = 0; i <= 2 * n; ++i) {
                Exn[i] += xn;
                xn *= x[j];
            }
            xn = 1;
            for (size_type i = 0; i <= n; ++i) {
                b[i] += y[j] * xn;
                xn *= x[j];
            }
        }
        for (size_type i = 0; i <= n; ++i)
            for (size_type j = 0; j <= n; ++j)
                A(i, j) = Exn[i + j];
        return matrix<T>::solve(A.LUP(), b);
    }

// 带约束的多项式拟合
    template<class T = double>
    matrix<T> polyfit(const matrix<T> &x, const matrix<T> &y, typename matrix<T>::size_type n,
                      const matrix<T> &xf, const matrix<T> &yf) {
        // assert x.size() == y.size()
        // assert x, y is a vector
        // assert xf.size() == yf.size()
        // assert xf, yf is a vector
        using size_type = typename matrix<T>::size_type;
        auto size = x.row();
        auto sizef = xf.row();
        if (size == 1)
            size = x.col();
        if (sizef == 1)
            sizef = xf.col();
        matrix<T> A(n + 1 + sizef, n + 1 + sizef);
        auto Exn = matrix<T>::zeros(2 * n + 1, 1);
        auto b = matrix<T>::zeros(n + 1 + sizef, 1);
        for (size_type j = 0; j < size; ++j) {
            T xn = 1;
            for (size_type i = 0; i <= 2 * n; ++i) {
                Exn[i] += xn;
                xn *= x[j];
            }
            xn = 1;
            for (size_type i = 0; i <= n; ++i) {
                b[i] += y[j] * xn;
                xn *= x[j];
            }
        }
        for (size_type i = 0; i <= n; ++i)
            for (size_type j = 0; j <= n; ++j)
                A(i, j) = Exn[i + j];
        for (size_type i = 1; i <= sizef; ++i) {
            A(0, n + i) = 1;
            A(n + i, 0) = 1;
            for (size_type j = 1; j <= n; ++j) {
                A(j, n + i) = xf[i - 1] * A(j - 1, n + i);
                A(n + i, j) = A(j, n + i);
            }
            b[n + i] = yf[i - 1];
        }
        return matrix<T>::solve(A.LUP(), b).sub(0, 0, n + 1, 1);
    }

    template<class T = double>
    matrix<T> polyval(const matrix<T> &p, const matrix<T> &x) {
        // assert p is a vector
        // assert x is a vector
        using size_type = typename matrix<T>::size_type;
        auto size = x.row();
        if (size == 1)
            size = x.col();
        auto n = p.row();
        auto y = matrix<T>::zeros(x.row(), x.col());
        for (size_type i = 0; i < size; ++i) {
            T xn = 1;
            for (size_type j = 0; j < n; ++j) {
                y[i] += p[j] * xn;
                xn *= x[i];
            }
        }
        return y;
    }

}// namespace ocean

#endif// OFIT_HPP
