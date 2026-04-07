/**
 * @file    matrix.hpp
 * @brief   Comprehensive mathematical matrix library with Strassen / Coppersmith-Winograd
 *          multiplication, LU / LUP / Cholesky decompositions, and linear solvers.
 * @author  Oscilla
 * @date    2026-04-07
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <random>
#include <tuple>
#include <utility>

namespace oscilla::math {

/**
 * @brief A dynamic-size mathematical matrix with element-wise and linear-algebra operations.
 *
 * Supports naive, Strassen, and Coppersmith-Winograd matrix multiplication
 * (dispatched automatically by dimension), LU / LUP / Cholesky decompositions,
 * forward/back substitution solvers, and element-wise math functions.
 *
 * @tparam T element type, defaults to double
 */
template <class T = double>
class Matrix {
public:
    using size_type = std::size_t;

    // ----------------------------------------------------------------
    //  Constructors
    // ----------------------------------------------------------------

    /** @brief Default constructor. Creates an empty 0x0 matrix. */
    constexpr Matrix() noexcept : rows_(0), cols_(0) {}

    /** @brief Constructs a rows x cols matrix (elements are uninitialized). */
    Matrix(size_type rows, size_type cols)
        : data_(std::make_unique<T[]>(rows * cols)), rows_(rows), cols_(cols) {}

    /** @brief Constructs a rows x cols matrix filled with val. */
    Matrix(size_type rows, size_type cols, const T& val)
        : data_(std::make_unique<T[]>(rows * cols)), rows_(rows), cols_(cols) {
        auto n = rows * cols;
        for (size_type i = 0; i < n; ++i)
            data_[i] = val;
    }

    /** @brief Constructs from a nested initializer list. Shorter rows are zero-padded. */
    Matrix(std::initializer_list<std::initializer_list<T>> list)
        : rows_(list.size()), cols_(0) {
        if (rows_ == 0)
            return;
        cols_ = list.begin()->size();
        data_ = std::make_unique<T[]>(rows_ * cols_);
        for (size_type i = 0; i < rows_; ++i) {
            auto n = std::min(cols_, list.begin()[i].size());
            size_type j = 0;
            for (; j < n; ++j)
                data_[i * cols_ + j] = list.begin()[i].begin()[j];
            for (; j < cols_; ++j)
                data_[i * cols_ + j] = T(0);
        }
    }

    // ----------------------------------------------------------------
    //  Copy / move control
    // ----------------------------------------------------------------

    /** @brief Copy constructor. */
    Matrix(const Matrix& other)
        : data_(std::make_unique<T[]>(other.rows_ * other.cols_)),
          rows_(other.rows_), cols_(other.cols_) {
        auto n = other.rows_ * other.cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = other.data_[i];
    }

    /** @brief Move constructor. */
    Matrix(Matrix&& other) noexcept
        : data_(std::move(other.data_)), rows_(other.rows_), cols_(other.cols_) {
        other.rows_ = other.cols_ = 0;
    }

    /** @brief Copy assignment. */
    Matrix& operator=(const Matrix& other) & {
        if (this != &other) {
            auto n = other.rows_ * other.cols_;
            if (rows_ * cols_ != n)
                data_ = std::make_unique<T[]>(n);
            rows_ = other.rows_;
            cols_ = other.cols_;
            for (size_type i = 0; i < n; ++i)
                data_[i] = other.data_[i];
        }
        return *this;
    }

    /** @brief Move assignment. */
    Matrix& operator=(Matrix&& other) & noexcept {
        if (this != &other) {
            data_ = std::move(other.data_);
            rows_ = other.rows_;
            cols_ = other.cols_;
            other.data_.reset();
            other.rows_ = other.cols_ = 0;
        }
        return *this;
    }

    // ----------------------------------------------------------------
    //  Accessors
    // ----------------------------------------------------------------

    /** @brief Returns the raw pointer to element storage. */
    [[nodiscard]] T* data() const { return data_.get(); }

    /** @brief Returns the number of rows. */
    [[nodiscard]] size_type rows() const { return rows_; }

    /** @brief Returns the number of columns. */
    [[nodiscard]] size_type cols() const { return cols_; }

    /** @brief Returns a 1x2 Matrix<size_type> containing [rows, cols]. */
    [[nodiscard]] Matrix<size_type> size() const {
        Matrix<size_type> s(1, 2);
        s[0] = rows_;
        s[1] = cols_;
        return s;
    }

    // ----------------------------------------------------------------
    //  Element access
    // ----------------------------------------------------------------

    /** @brief 2-D element access (row i, column j). */
    T& operator()(size_type i, size_type j) { return data_[i * cols_ + j]; }

    /** @brief 2-D const element access (row i, column j). */
    const T& operator()(size_type i, size_type j) const { return data_[i * cols_ + j]; }

    /** @brief Linear (flat) element access. */
    T& operator[](size_type i) { return data_[i]; }

    /** @brief Linear (flat) const element access. */
    const T& operator[](size_type i) const { return data_[i]; }

    // ----------------------------------------------------------------
    //  Shape operations
    // ----------------------------------------------------------------

    /** @brief Reshapes to rows x cols. Reallocates only if total size differs. */
    void reshape(size_type rows, size_type cols) & {
        auto n = rows * cols;
        if (n == 0) {
            clear();
            rows_ = cols_ = 0;
            return;
        }
        auto np = rows_ * cols_;
        rows_ = rows;
        cols_ = cols;
        if (n == np)
            return;
        data_ = std::make_unique<T[]>(n);
    }

    /** @brief Overload accepting a Matrix<size_type>. */
    void reshape(const Matrix<size_type>& sz) & { reshape(sz[0], sz[1]); }

    /** @brief Clears all data, yielding a 0x0 matrix. */
    void clear() & {
        data_.reset();
        rows_ = cols_ = 0;
    }

    /** @brief Extracts a submatrix copy starting at (i, j) of size rows x cols. */
    [[nodiscard]] Matrix sub(size_type i, size_type j, size_type rows, size_type cols) const {
        Matrix b(rows, cols);
        for (size_type k = 0; k < rows; ++k)
            for (size_type l = 0; l < cols; ++l)
                b(k, l) = (*this)(i + k, j + l);
        return b;
    }

    /** @brief Embeds matrix b at position (i, j) in this matrix. */
    void replace(size_type i, size_type j, const Matrix& b) & {
        for (size_type k = 0; k < b.rows_; ++k)
            for (size_type l = 0; l < b.cols_; ++l)
                (*this)(i + k, j + l) = b(k, l);
    }

    // ----------------------------------------------------------------
    //  Transpose
    // ----------------------------------------------------------------

    /** @brief Returns the transpose (copy). */
    [[nodiscard]] Matrix transpose() const & {
        Matrix b(cols_, rows_);
        for (size_type i = 0; i < rows_; ++i)
            for (size_type j = 0; j < cols_; ++j)
                b(j, i) = (*this)(i, j);
        return b;
    }

    /** @brief In-place transpose for square; swap dims for vectors; else copy. */
    Matrix transpose() && {
        if (rows_ == cols_) {
            for (size_type i = 0; i < rows_; ++i)
                for (size_type j = i + 1; j < cols_; ++j)
                    std::swap((*this)(i, j), (*this)(j, i));
            return *this;
        }
        if (rows_ <= 1 || cols_ <= 1) {
            std::swap(rows_, cols_);
            return *this;
        }
        Matrix b(cols_, rows_);
        for (size_type i = 0; i < rows_; ++i)
            for (size_type j = 0; j < cols_; ++j)
                b(j, i) = (*this)(i, j);
        return b;
    }

    // ----------------------------------------------------------------
    //  Type conversion
    // ----------------------------------------------------------------

    /** @brief Element-wise static_cast to another type (copy). */
    template <class U>
    Matrix<U> cast() const & {
        Matrix<U> b(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            b[i] = static_cast<U>(data_[i]);
        return b;
    }

    /** @brief Element-wise static_cast to another type (in-place when sizeof matches). */
    template <class U>
    Matrix<U> cast() && {
        auto n = rows_ * cols_;
        if constexpr (sizeof(T) == sizeof(U)) {
            for (size_type i = 0; i < n; ++i)
                data_[i] = static_cast<U>(data_[i]);
            // reinterpret the storage -- safe because sizeof matches and we just
            // overwrote every element.
            Matrix<U> b;
            b.data_.reset(reinterpret_cast<U*>(data_.release()));
            b.rows_ = rows_;
            b.cols_ = cols_;
            return b;
        }
        Matrix<U> b(rows_, cols_);
        for (size_type i = 0; i < n; ++i)
            b[i] = static_cast<U>(data_[i]);
        return b;
    }

    // ----------------------------------------------------------------
    //  Comparison
    // ----------------------------------------------------------------

    /** @brief Element-wise equality test. */
    bool operator==(const Matrix& other) const {
        if (rows_ != other.rows_ || cols_ != other.cols_)
            return false;
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            if (data_[i] != other.data_[i])
                return false;
        return true;
    }

    // ----------------------------------------------------------------
    //  Matrix-matrix arithmetic (const&)
    // ----------------------------------------------------------------

    /** @brief Matrix addition (copy). */
    Matrix operator+(const Matrix& other) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] + other[i];
        return c;
    }

    /** @brief Matrix subtraction (copy). */
    Matrix operator-(const Matrix& other) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] - other[i];
        return c;
    }

    /** @brief Matrix multiplication. Dispatches to naive / Strassen / CW / block. */
    Matrix operator*(const Matrix& other) const & {
        const Matrix& a = *this;
        if (a.rows_ < 4 || a.cols_ < 4 || other.cols_ < 4)
            return naive_generate(a, other);
        if (a.rows_ == a.cols_ && other.rows_ == other.cols_ && !(a.rows_ & 1))
            return a.rows_ < 1000 ? strassen(a, other)
                                  : coppersmith_winograd(a, other);

        // block algorithm for non-square large matrices
        auto n = std::min(a.rows_, a.cols_) >> 1;
        if (n & 1) ++n;

        auto a11 = a.sub(0, 0, n, n);
        auto a12 = a.sub(0, n, n, a.cols_ - n);
        auto a21 = a.sub(n, 0, a.rows_ - n, n);
        auto a22 = a.sub(n, n, a.rows_ - n, a.cols_ - n);

        auto b11 = other.sub(0, 0, n, n);
        auto b12 = other.sub(0, n, n, other.cols_ - n);
        auto b21 = other.sub(n, 0, other.rows_ - n, n);
        auto b22 = other.sub(n, n, other.rows_ - n, other.cols_ - n);

        Matrix c(a.rows_, other.cols_);
        auto c11 = [&](size_type i, size_type j) -> T& { return c(i, j); };
        auto c12 = [&](size_type i, size_type j) -> T& { return c(i, j + n); };
        auto c21 = [&](size_type i, size_type j) -> T& { return c(i + n, j); };
        auto c22 = [&](size_type i, size_type j) -> T& { return c(i + n, j + n); };

        // C11 = A11*B11 + A12*B21
        auto p1 = a11 * b11;
        auto p2 = a12 * b21;
        for (size_type i = 0; i < n; ++i)
            for (size_type j = 0; j < n; ++j)
                c11(i, j) = p1(i, j) + p2(i, j);
        // C12 = A11*B12 + A12*B22
        p1 = a11 * b12;
        p2 = a12 * b22;
        for (size_type i = 0; i < n; ++i)
            for (size_type j = 0; j < other.cols_ - n; ++j)
                c12(i, j) = p1(i, j) + p2(i, j);
        // C21 = A21*B11 + A22*B21
        p1 = a21 * b11;
        p2 = a22 * b21;
        for (size_type i = 0; i < a.rows_ - n; ++i)
            for (size_type j = 0; j < n; ++j)
                c21(i, j) = p1(i, j) + p2(i, j);
        // C22 = A21*B12 + A22*B22
        p1 = a21 * b12;
        p2 = a22 * b22;
        for (size_type i = 0; i < a.rows_ - n; ++i)
            for (size_type j = 0; j < other.cols_ - n; ++j)
                c22(i, j) = p1(i, j) + p2(i, j);

        return c;
    }

    // ----------------------------------------------------------------
    //  Matrix-matrix arithmetic (&&)
    // ----------------------------------------------------------------

    /** @brief Matrix addition (in-place, reuses storage). */
    Matrix operator+(const Matrix& other) && {
        *this += other;
        return *this;
    }

    /** @brief Matrix subtraction (in-place, reuses storage). */
    Matrix operator-(const Matrix& other) && {
        *this -= other;
        return *this;
    }

    /** @brief Matrix multiplication (dispatched, may reuse storage). */
    Matrix operator*(const Matrix& other) && {
        Matrix& a = *this;
        if (a.rows_ < 4 || a.cols_ < 4 || other.cols_ < 4)
            return naive_generate(a, other);
        if (a.rows_ == a.cols_ && other.rows_ == other.cols_ && !(a.rows_ & 1))
            return a.rows_ < 1000 ? strassen(std::move(a), other)
                                  : coppersmith_winograd(std::move(a), other);

        // block algorithm
        auto n = std::min(a.rows_, a.cols_) >> 1;
        if (n & 1) ++n;

        auto a11 = a.sub(0, 0, n, n);
        auto a12 = a.sub(0, n, n, a.cols_ - n);
        auto a21 = a.sub(n, 0, a.rows_ - n, n);
        auto a22 = a.sub(n, n, a.rows_ - n, a.cols_ - n);

        auto b11 = other.sub(0, 0, n, n);
        auto b12 = other.sub(0, n, n, other.cols_ - n);
        auto b21 = other.sub(n, 0, other.rows_ - n, n);
        auto b22 = other.sub(n, n, other.rows_ - n, other.cols_ - n);

        Matrix c;
        if (a.cols_ != other.cols_)
            c = Matrix(a.rows_, other.cols_);
        else {
            c = std::move(a);
            a.rows_ = c.rows_;
            a.cols_ = c.cols_;
        }
        auto c11 = [&](size_type i, size_type j) -> T& { return c(i, j); };
        auto c12 = [&](size_type i, size_type j) -> T& { return c(i, j + n); };
        auto c21 = [&](size_type i, size_type j) -> T& { return c(i + n, j); };
        auto c22 = [&](size_type i, size_type j) -> T& { return c(i + n, j + n); };

        auto p1 = a11 * b11;
        auto p2 = a12 * b21;
        for (size_type i = 0; i < n; ++i)
            for (size_type j = 0; j < n; ++j)
                c11(i, j) = p1(i, j) + p2(i, j);
        p1 = a11 * b12;
        p2 = a12 * b22;
        for (size_type i = 0; i < n; ++i)
            for (size_type j = 0; j < other.cols_ - n; ++j)
                c12(i, j) = p1(i, j) + p2(i, j);
        p1 = a21 * b11;
        p2 = a22 * b21;
        for (size_type i = 0; i < a.rows_ - n; ++i)
            for (size_type j = 0; j < n; ++j)
                c21(i, j) = p1(i, j) + p2(i, j);
        p1 = a21 * b12;
        p2 = a22 * b22;
        for (size_type i = 0; i < a.rows_ - n; ++i)
            for (size_type j = 0; j < other.cols_ - n; ++j)
                c22(i, j) = p1(i, j) + p2(i, j);

        return c;
    }

    // ----------------------------------------------------------------
    //  Compound matrix-matrix assignment
    // ----------------------------------------------------------------

    /** @brief In-place matrix addition. */
    Matrix& operator+=(const Matrix& other) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] + other[i];
        return *this;
    }

    /** @brief In-place matrix subtraction. */
    Matrix& operator-=(const Matrix& other) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] - other[i];
        return *this;
    }

    /** @brief In-place matrix multiplication. */
    Matrix& operator*=(const Matrix& other) {
        *this = std::move(*this) * other;
        return *this;
    }

    // ----------------------------------------------------------------
    //  Scalar arithmetic (const&)
    // ----------------------------------------------------------------

    /** @brief Element-wise addition of a scalar (copy). */
    Matrix operator+(const T& scalar) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] + scalar;
        return c;
    }

    /** @brief Element-wise subtraction of a scalar (copy). */
    Matrix operator-(const T& scalar) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] - scalar;
        return c;
    }

    /** @brief Element-wise multiplication by a scalar (copy). */
    Matrix operator*(const T& scalar) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] * scalar;
        return c;
    }

    /** @brief Element-wise division by a scalar (copy). */
    Matrix operator/(const T& scalar) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] / scalar;
        return c;
    }

    // ----------------------------------------------------------------
    //  Scalar arithmetic (&&)
    // ----------------------------------------------------------------

    /** @brief Element-wise addition of a scalar (in-place). */
    Matrix operator+(const T& scalar) && {
        *this += scalar;
        return *this;
    }

    /** @brief Element-wise subtraction of a scalar (in-place). */
    Matrix operator-(const T& scalar) && {
        *this -= scalar;
        return *this;
    }

    /** @brief Element-wise multiplication by a scalar (in-place). */
    Matrix operator*(const T& scalar) && {
        *this *= scalar;
        return *this;
    }

    /** @brief Element-wise division by a scalar (in-place). */
    Matrix operator/(const T& scalar) && {
        *this /= scalar;
        return *this;
    }

    // ----------------------------------------------------------------
    //  Scalar compound assignment
    // ----------------------------------------------------------------

    /** @brief In-place element-wise scalar addition. */
    Matrix& operator+=(const T& scalar) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] + scalar;
        return *this;
    }

    /** @brief In-place element-wise scalar subtraction. */
    Matrix& operator-=(const T& scalar) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] - scalar;
        return *this;
    }

    /** @brief In-place element-wise scalar multiplication. */
    Matrix& operator*=(const T& scalar) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] * scalar;
        return *this;
    }

    /** @brief In-place element-wise scalar division. */
    Matrix& operator/=(const T& scalar) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] / scalar;
        return *this;
    }

    // ----------------------------------------------------------------
    //  Scalar fill and unary negation
    // ----------------------------------------------------------------

    /** @brief Fills every element with scalar. */
    Matrix& operator=(const T& scalar) {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = scalar;
        return *this;
    }

    /** @brief Unary negation (copy). */
    Matrix operator-() const & {
        Matrix b(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            b[i] = -data_[i];
        return b;
    }

    /** @brief Unary negation (in-place). */
    Matrix operator-() && {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = -data_[i];
        return *this;
    }

    // ================================================================
    //  Static factory methods
    // ================================================================

    /** @brief Creates an n x n identity matrix. */
    static Matrix identity(size_type n) {
        Matrix a(n, n, T(0));
        for (size_type i = 0; i < n; ++i)
            a(i, i) = T(1);
        return a;
    }

    /** @brief Creates a rows x cols zero matrix. */
    static Matrix zeros(size_type rows, size_type cols) {
        return Matrix(rows, cols, T(0));
    }

    /** @brief Creates a zero matrix sized by a Matrix<size_type>. */
    static Matrix zeros(const Matrix<size_type>& sz) {
        return zeros(sz[0], sz[1]);
    }

    /** @brief Creates a rows x cols matrix of ones. */
    static Matrix ones(size_type rows, size_type cols) {
        return Matrix(rows, cols, T(1));
    }

    /** @brief Creates a matrix of ones sized by a Matrix<size_type>. */
    static Matrix ones(const Matrix<size_type>& sz) {
        return ones(sz[0], sz[1]);
    }

    /** @brief Creates a rows x cols matrix with uniform [0, 1] random elements. */
    static Matrix rand(size_type rows, size_type cols) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<T> dis(T(0), T(1));
        Matrix a(rows, cols);
        auto n = rows * cols;
        for (size_type i = 0; i < n; ++i)
            a[i] = dis(gen);
        return a;
    }

    /** @brief Creates a diagonal matrix from a row or column vector. */
    static Matrix diag(const Matrix<T>& vec) {
        auto n = vec.rows_;
        if (n == 1) n = vec.cols_;
        Matrix<T> b(n, n, T(0));
        for (size_type i = 0; i < n; ++i)
            b(i, i) = vec[i];
        return b;
    }

    /** @brief Extracts the diagonal of a square matrix as a 1 x n row vector. */
    [[nodiscard]] Matrix diag() const {
        auto n = rows_;
        Matrix b(1, n);
        for (size_type i = 0; i < n; ++i)
            b(0, i) = (*this)(i, i);
        return b;
    }

    /** @brief Creates a 1 x n row vector of n linearly spaced values from a to b. */
    static Matrix linspace(const T& a, const T& b, size_type n) {
        Matrix v(1, n);
        for (size_type i = 0; i < n; ++i)
            v[i] = a + (b - a) * static_cast<T>(i) / static_cast<T>(n - 1);
        return v;
    }

    /** @brief Creates a 1 x n row vector of n logarithmically spaced values from 10^a to 10^b. */
    static Matrix logspace(const T& a, const T& b, size_type n) {
        Matrix v(1, n);
        for (size_type i = 0; i < n; ++i)
            v[i] = std::pow(T(10), a + (b - a) * static_cast<T>(i) / static_cast<T>(n - 1));
        return v;
    }

    // ================================================================
    //  Element-wise math methods
    // ================================================================

    /** @brief Element-wise power (copy). */
    [[nodiscard]] Matrix pow(const T& exponent) const & {
        Matrix b(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            b[i] = std::pow(data_[i], exponent);
        return b;
    }

    /** @brief Element-wise power (in-place). */
    Matrix pow(const T& exponent) && {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = std::pow(data_[i], exponent);
        return *this;
    }

    /** @brief Element-wise square root (copy). */
    [[nodiscard]] Matrix sqrt() const & {
        Matrix b(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            b[i] = std::sqrt(data_[i]);
        return b;
    }

    /** @brief Element-wise square root (in-place). */
    Matrix sqrt() && {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = std::sqrt(data_[i]);
        return *this;
    }

    // ================================================================
    //  Numerical methods
    // ================================================================

    /** @brief Inner (dot) product of two vectors. */
    [[nodiscard]] T dot(const Matrix& other) const {
        T sum = T(0);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            sum = sum + data_[i] * other[i];
        return sum;
    }

    /** @brief Hadamard (element-wise) product (copy). */
    [[nodiscard]] Matrix scalar_mul(const Matrix& other) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] * other[i];
        return c;
    }

    /** @brief Hadamard (element-wise) product (in-place). */
    [[nodiscard]] Matrix scalar_mul(const Matrix& other) && {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] * other[i];
        return *this;
    }

    /** @brief Element-wise division (copy). */
    [[nodiscard]] Matrix scalar_div(const Matrix& other) const & {
        Matrix c(rows_, cols_);
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            c[i] = data_[i] / other[i];
        return c;
    }

    /** @brief Element-wise division (in-place). */
    [[nodiscard]] Matrix scalar_div(const Matrix& other) && {
        auto n = rows_ * cols_;
        for (size_type i = 0; i < n; ++i)
            data_[i] = data_[i] / other[i];
        return *this;
    }

    // ----------------------------------------------------------------
    //  Reductions
    // ----------------------------------------------------------------

    /** @brief Column-wise sum. Returns a 1 x cols row vector. */
    [[nodiscard]] Matrix sum() const {
        if (rows_ == 1) {
            auto b = zeros(1, 1);
            for (size_type j = 0; j < cols_; ++j)
                b[0] += data_[j];
            return b;
        }
        auto b = zeros(1, cols_);
        for (size_type i = 0; i < rows_; ++i)
            for (size_type j = 0; j < cols_; ++j)
                b[j] += (*this)(i, j);
        return b;
    }

    /** @brief Column-wise mean. Returns a 1 x cols row vector. */
    [[nodiscard]] Matrix mean() const {
        if (rows_ == 1) {
            auto b = zeros(1, 1);
            for (size_type j = 0; j < cols_; ++j)
                b[0] += data_[j];
            b[0] /= static_cast<T>(cols_);
            return b;
        }
        auto b = zeros(1, cols_);
        for (size_type j = 0; j < cols_; ++j) {
            for (size_type i = 0; i < rows_; ++i)
                b[j] += (*this)(i, j);
            b[j] /= static_cast<T>(rows_);
        }
        return b;
    }

    // ================================================================
    //  Decompositions
    // ================================================================

    /** @brief LU decomposition (no pivoting). In-place for rvalue, copy for lvalue. */
    std::pair<Matrix, Matrix> lu() && {
        auto n = rows_;
        auto l = identity(n);
        Matrix& u = *this;
        for (size_type j = 0; j < n - 1; ++j)
            for (size_type i = j + 1; i < n; ++i) {
                auto lij = u(i, j) / u(j, j);
                l(i, j) = lij;
                for (size_type k = j; k < n; ++k)
                    u(i, k) = u(i, k) - lij * u(j, k);
            }
        return {l, u};
    }

    /** @brief LU decomposition (copy overload). */
    [[nodiscard]] std::pair<Matrix, Matrix> lu() const & {
        Matrix a(*this);
        return std::move(a).lu();
    }

    /** @brief LUP decomposition with partial pivoting. Returns {L, U, P}. */
    std::tuple<Matrix, Matrix, Matrix> lup() && {
        auto n = rows_;
        auto l = identity(n);
        auto p = std::make_unique<size_type[]>(n);
        for (size_type i = 0; i < n; ++i)
            p[i] = i;
        Matrix& u = *this;
        size_type i, j, k;
        for (j = 0; j < n - 1; ++j) {
            // find pivot
            i = j;
            for (k = j + 1; k < n; ++k)
                if (std::abs(u(k, j)) > std::abs(u(i, j)))
                    i = k;
            // swap rows of U
            for (k = j; k < n; ++k)
                std::swap(u(j, k), u(i, k));
            // swap rows of L (only the already-computed part)
            for (k = 0; k < j; ++k)
                std::swap(l(j, k), l(i, k));
            // swap permutation
            std::swap(p[j], p[i]);
            // elimination
            for (i = j + 1; i < n; ++i) {
                auto lij = u(i, j) / u(j, j);
                l(i, j) = lij;
                for (k = j; k < n; ++k)
                    u(i, k) = u(i, k) - lij * u(j, k);
            }
        }
        Matrix pm(n, n, T(0));
        for (i = 0; i < n; ++i)
            pm(i, p[i]) = T(1);
        return {l, u, pm};
    }

    /** @brief LUP decomposition (copy overload). */
    [[nodiscard]] std::tuple<Matrix, Matrix, Matrix> lup() const & {
        Matrix a(*this);
        return std::move(a).lup();
    }

    /** @brief Cholesky decomposition for symmetric positive-definite matrices. */
    Matrix cholesky() && {
        auto n = rows_;
        Matrix& l = *this;
        for (size_type j = 0; j < n; ++j) {
            auto ljj = std::sqrt(l(j, j));
            l(j, j) = ljj;
            for (size_type i = j + 1; i < n; ++i)
                l(i, j) = l(i, j) / ljj;
            for (size_type k = j + 1; k < n; ++k)
                for (size_type i = k; i < n; ++i)
                    l(i, k) = l(i, k) - l(i, j) * l(k, j);
        }
        // zero out upper triangle
        for (size_type i = 0; i < n; ++i)
            for (size_type j = i + 1; j < n; ++j)
                l(i, j) = T(0);
        return l;
    }

    /** @brief Cholesky decomposition (copy overload). */
    [[nodiscard]] Matrix cholesky() const & {
        Matrix a(*this);
        return std::move(a).cholesky();
    }

    // ================================================================
    //  Solvers
    // ================================================================

    /** @brief Solves Ax = b given an LU decomposition pair. */
    static Matrix solve(const std::pair<Matrix, Matrix>& lu_pair, const Matrix& b) {
        const auto& l = lu_pair.first;
        const auto& u = lu_pair.second;
        auto n = l.rows();
        auto m = b.cols();
        // forward substitution: Ly = b
        Matrix y;
        y.reshape(b.size());
        for (size_type j = 0; j < n; ++j) {
            for (size_type i = 0; i < m; ++i) {
                auto& yj = y(j, i);
                yj = b(j, i);
                for (size_type k = 0; k < j; ++k)
                    yj -= l(j, k) * y(k, i);
                yj /= l(j, j);
            }
        }
        // back substitution: Ux = y
        auto x = std::move(y);
        for (size_type j = n - 1; j < n; --j)
            for (size_type i = 0; i < m; ++i) {
                auto& xj = x(j, i);
                for (size_type k = j + 1; k < n; ++k)
                    xj -= u(j, k) * x(k, i);
                xj /= u(j, j);
            }
        return x;
    }

    /** @brief Solves Ax = b given an LUP decomposition tuple. */
    static Matrix solve(const std::tuple<Matrix, Matrix, Matrix>& lup_tuple, const Matrix& b) {
        const auto& l = std::get<0>(lup_tuple);
        const auto& u = std::get<1>(lup_tuple);
        const auto& p = std::get<2>(lup_tuple);
        auto pb = p * b;
        auto lu_pair = std::make_pair(l, u);
        return solve(lu_pair, pb);
    }

private:
    std::unique_ptr<T[]> data_;
    size_type rows_, cols_;

    // ----------------------------------------------------------------
    //  Private multiplication algorithms
    // ----------------------------------------------------------------

    /** @brief Naive O(n^3) matrix multiplication for small matrices. */
    static Matrix naive_generate(const Matrix& a, const Matrix& b) {
        auto m = a.rows_, l = a.cols_, n = b.cols_;
        Matrix c(m, n);
        for (size_type i = 0; i < m; ++i)
            for (size_type j = 0; j < n; ++j) {
                T sum = T(0);
                for (size_type k = 0; k < l; ++k)
                    sum = sum + a(i, k) * b(k, j);
                c(i, j) = sum;
            }
        return c;
    }

    /** @brief Strassen multiplication, fills C. */
    static void strassen_impl(const Matrix& a, const Matrix& b, Matrix& c) {
        auto n = a.rows_;
        n >>= 1;

        auto a11 = a.sub(0, 0, n, n);
        auto a12 = a.sub(0, n, n, n);
        auto a21 = a.sub(n, 0, n, n);
        auto a22 = a.sub(n, n, n, n);

        auto b11 = b.sub(0, 0, n, n);
        auto b12 = b.sub(0, n, n, n);
        auto b21 = b.sub(n, 0, n, n);
        auto b22 = b.sub(n, n, n, n);

        auto c11 = [&](size_type i, size_type j) -> T& { return c(i, j); };
        auto c12 = [&](size_type i, size_type j) -> T& { return c(i, j + n); };
        auto c21 = [&](size_type i, size_type j) -> T& { return c(i + n, j); };
        auto c22 = [&](size_type i, size_type j) -> T& { return c(i + n, j + n); };

        auto m1 = (a11 + a22) * (b11 + b22);
        auto m2 = (a21 + a22) * b11;
        auto m3 = a11 * (b12 - b22);
        auto m4 = a22 * (b21 - b11);
        auto m5 = (a11 + a12) * b22;
        auto m6 = (a21 - a11) * (b11 + b12);
        auto m7 = (a12 - a22) * (b21 + b22);

        for (size_type i = 0; i < n; ++i)
            for (size_type j = 0; j < n; ++j) {
                c11(i, j) = m1(i, j) + m4(i, j) - m5(i, j) + m7(i, j);
                c12(i, j) = m3(i, j) + m5(i, j);
                c21(i, j) = m2(i, j) + m4(i, j);
                c22(i, j) = m1(i, j) - m2(i, j) + m3(i, j) + m6(i, j);
            }
    }

    /** @brief Strassen multiplication returning a new matrix. */
    static Matrix strassen(const Matrix& a, const Matrix& b) {
        auto n = a.rows_;
        Matrix c(n, n);
        strassen_impl(a, b, c);
        return c;
    }

    /** @brief Strassen multiplication, reusing a's storage. */
    static Matrix strassen(Matrix&& a, const Matrix& b) {
        strassen_impl(a, b, a);
        return a;
    }

    /** @brief Coppersmith-Winograd multiplication, fills C. */
    static void coppersmith_winograd_impl(const Matrix& a, const Matrix& b, Matrix& c) {
        auto n = a.rows_;
        n >>= 1;

        auto a11 = a.sub(0, 0, n, n);
        auto a12 = a.sub(0, n, n, n);
        auto a21 = a.sub(n, 0, n, n);
        auto a22 = a.sub(n, n, n, n);

        auto b11 = b.sub(0, 0, n, n);
        auto b12 = b.sub(0, n, n, n);
        auto b21 = b.sub(n, 0, n, n);
        auto b22 = b.sub(n, n, n, n);

        auto c11 = [&](size_type i, size_type j) -> T& { return c(i, j); };
        auto c12 = [&](size_type i, size_type j) -> T& { return c(i, j + n); };
        auto c21 = [&](size_type i, size_type j) -> T& { return c(i + n, j); };
        auto c22 = [&](size_type i, size_type j) -> T& { return c(i + n, j + n); };

        auto s1 = a21 + a22;
        auto s2 = s1 - a11;
        auto s3 = a11 - a21;
        auto s4 = a12 - s2;

        auto t1 = b12 - b11;
        auto t2 = b22 - t1;
        auto t3 = b22 - b12;
        auto t4 = t2 - b21;

        auto m1 = a11 * b11;
        auto m2 = a12 * b21;
        auto m3 = s4 * b22;
        auto m4 = a22 * t4;
        auto m5 = s1 * t1;
        auto m6 = s2 * t2;
        auto m7 = s3 * t3;

        auto u2 = m1 + m6;
        auto u3 = u2 + m7;

        for (size_type i = 0; i < n; ++i)
            for (size_type j = 0; j < n; ++j) {
                c11(i, j) = m1(i, j) + m2(i, j);
                c12(i, j) = u2(i, j) + m5(i, j) + m3(i, j);
                c21(i, j) = u3(i, j) - m4(i, j);
                c22(i, j) = u3(i, j) + m5(i, j);
            }
    }

    /** @brief Coppersmith-Winograd multiplication returning a new matrix. */
    static Matrix coppersmith_winograd(const Matrix& a, const Matrix& b) {
        auto n = a.rows_;
        Matrix c(n, n);
        coppersmith_winograd_impl(a, b, c);
        return c;
    }

    /** @brief Coppersmith-Winograd multiplication, reusing a's storage. */
    static Matrix coppersmith_winograd(Matrix&& a, const Matrix& b) {
        coppersmith_winograd_impl(a, b, a);
        return a;
    }
};

// ====================================================================
//  Free-function reverse-scalar operators
// ====================================================================

/** @brief scalar + Matrix. */
template <class T>
Matrix<T> operator+(const T& scalar, const Matrix<T>& a) {
    return a + scalar;
}

/** @brief scalar + Matrix (rvalue). */
template <class T>
Matrix<T> operator+(const T& scalar, Matrix<T>&& a) {
    return std::move(a) + scalar;
}

/** @brief scalar - Matrix. */
template <class T>
Matrix<T> operator-(const T& scalar, const Matrix<T>& a) {
    Matrix<T> b(a.rows(), a.cols());
    auto n = a.rows() * a.cols();
    for (typename Matrix<T>::size_type i = 0; i < n; ++i)
        b[i] = scalar - a[i];
    return b;
}

/** @brief scalar - Matrix (rvalue). */
template <class T>
Matrix<T> operator-(const T& scalar, Matrix<T>&& a) {
    auto n = a.rows() * a.cols();
    for (typename Matrix<T>::size_type i = 0; i < n; ++i)
        a[i] = scalar - a[i];
    return a;
}

/** @brief scalar * Matrix. */
template <class T>
Matrix<T> operator*(const T& scalar, const Matrix<T>& a) {
    return a * scalar;
}

/** @brief scalar * Matrix (rvalue). */
template <class T>
Matrix<T> operator*(const T& scalar, Matrix<T>&& a) {
    return std::move(a) * scalar;
}

/** @brief scalar / Matrix. */
template <class T>
Matrix<T> operator/(const T& scalar, const Matrix<T>& a) {
    Matrix<T> b(a.rows(), a.cols());
    auto n = a.rows() * a.cols();
    for (typename Matrix<T>::size_type i = 0; i < n; ++i)
        b[i] = scalar / a[i];
    return b;
}

/** @brief scalar / Matrix (rvalue). */
template <class T>
Matrix<T> operator/(const T& scalar, Matrix<T>&& a) {
    auto n = a.rows() * a.cols();
    for (typename Matrix<T>::size_type i = 0; i < n; ++i)
        a[i] = scalar / a[i];
    return std::move(a);
}

// ====================================================================
//  Free-function element-wise power
// ====================================================================

/** @brief Element-wise scalar^Matrix_exponent, i.e. pow(base, exp) for each exp element. */
template <class T>
Matrix<T> pow(const T& base, const Matrix<T>& exponent) {
    Matrix<T> b(exponent.rows(), exponent.cols());
    for (typename Matrix<T>::size_type i = 0; i < exponent.rows(); ++i)
        for (typename Matrix<T>::size_type j = 0; j < exponent.cols(); ++j)
            b(i, j) = std::pow(base, exponent(i, j));
    return b;
}

} // namespace oscilla::math
