/**
 * @file    curve_fit.hpp
 * @brief   多项式拟合与求值
 * @author  Oscilla
 * @date    2026-04-07
 */

#pragma once

#include "matrix.hpp"

namespace oscilla::math {

/**
 * @brief 多项式拟合（最小二乘法）。
 *
 * @param x  自变量列向量
 * @param y  因变量列向量
 * @param n  拟合多项式次数
 * @return   多项式系数列向量 [a0, a1, ..., an]（从低次到高次）
 */
template <class T = double>
Matrix<T> poly_fit(const Matrix<T>& x, const Matrix<T>& y, typename Matrix<T>::size_type n) {
    using size_type = typename Matrix<T>::size_type;
    auto count = x.rows();
    if (count == 1) count = x.cols();

    Matrix<T> a(n + 1, n + 1);
    auto exn = Matrix<T>::zeros(2 * n + 1, 1);
    auto b = Matrix<T>::zeros(n + 1, 1);

    for (size_type j = 0; j < count; ++j) {
        T xn = 1;
        for (size_type i = 0; i <= 2 * n; ++i) {
            exn[i] += xn;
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
            a(i, j) = exn[i + j];

    return Matrix<T>::solve(a.lup(), b);
}

/**
 * @brief 带约束的多项式拟合。
 *
 * @param x   自变量列向量
 * @param y   因变量列向量
 * @param n   拟合多项式次数
 * @param xf  约束点 x 坐标列向量
 * @param yf  约束点 y 坐标列向量
 * @return    多项式系数列向量 [a0, a1, ..., an]
 */
template <class T = double>
Matrix<T> poly_fit(const Matrix<T>& x, const Matrix<T>& y, typename Matrix<T>::size_type n,
                   const Matrix<T>& xf, const Matrix<T>& yf) {
    using size_type = typename Matrix<T>::size_type;
    auto count = x.rows();
    auto countf = xf.rows();
    if (count == 1) count = x.cols();
    if (countf == 1) countf = xf.cols();

    Matrix<T> a(n + 1 + countf, n + 1 + countf);
    auto exn = Matrix<T>::zeros(2 * n + 1, 1);
    auto b = Matrix<T>::zeros(n + 1 + countf, 1);

    for (size_type j = 0; j < count; ++j) {
        T xn = 1;
        for (size_type i = 0; i <= 2 * n; ++i) {
            exn[i] += xn;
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
            a(i, j) = exn[i + j];

    for (size_type i = 1; i <= countf; ++i) {
        a(0, n + i) = 1;
        a(n + i, 0) = 1;
        for (size_type j = 1; j <= n; ++j) {
            a(j, n + i) = xf[i - 1] * a(j - 1, n + i);
            a(n + i, j) = a(j, n + i);
        }
        b[n + i] = yf[i - 1];
    }
    return Matrix<T>::solve(a.lup(), b).sub(0, 0, n + 1, 1);
}

/**
 * @brief 多项式求值。
 *
 * @param p  系数列向量 [a0, a1, ..., an]（从低次到高次）
 * @param x  自变量向量
 * @return   求值结果向量
 */
template <class T = double>
Matrix<T> poly_val(const Matrix<T>& p, const Matrix<T>& x) {
    using size_type = typename Matrix<T>::size_type;
    auto count = x.rows();
    if (count == 1) count = x.cols();
    auto n = p.rows();
    auto y = Matrix<T>::zeros(x.rows(), x.cols());
    for (size_type i = 0; i < count; ++i) {
        T xn = 1;
        for (size_type j = 0; j < n; ++j) {
            y[i] += p[j] * xn;
            xn *= x[i];
        }
    }
    return y;
}

} // namespace oscilla::math
