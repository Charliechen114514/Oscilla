#ifndef MATRIX_HPP
#define MATRIX_HPP

#include <cmath>
#include <initializer_list>
#include <random>
#include <memory>

namespace ocean {

    template<class T = double>
    class matrix {
    public:
        using size_type = size_t;

        /* 构造函数 */
        constexpr matrix() noexcept: Row(0), Col(0) {}

        matrix(size_type row, size_type col) : Data(std::make_unique<T[]>(row * col)), Row(row), Col(col) {}

        matrix(size_type row, size_type col, const T &val) : Data(std::make_unique<T[]>(row * col)), Row(row),
                                                             Col(col) {
            auto n = row * col;
            for (size_type i = 0; i < n; ++i)
                Data[i] = val;
        }

        constexpr matrix(std::initializer_list<std::initializer_list<T>> list)
                : Row(list.size()), Col(0) {
            if (Row == 0)
                return;
            Col = list.begin()->size();
            Data = std::make_unique<T[]>(Row * Col);
            for (size_type i = 0; i < Row; ++i) {
                auto n = std::min(Col, list.begin()[i].size());
                size_type j = 0;
                for (; j < n; ++j)
                    Data[i * Col + j] = list.begin()[i].begin()[j];
                for (; j < Col; ++j)
                    Data[i * Col + j] = 0;
            }
        }

        /* 拷贝控制 */
        matrix(const matrix &A) : Data(std::make_unique<T[]>(A.Row * A.Col)), Row(A.Row), Col(A.Col) {
            auto n = A.Row * A.Col;
            for (size_type i = 0; i < n; ++i)
                Data[i] = A.Data[i];
        }

        matrix(matrix &&A) noexcept: Data(std::move(A.Data)), Row(A.Row), Col(A.Col) { A.Row = A.Col = 0; }

        matrix &operator=(const matrix &A) &{
            if (this != &A) {
                auto n = A.Row * A.Col;
                if (Row * Col != n)
                    Data = std::make_unique<T[]>(n);
                Row = A.Row;
                Col = A.Col;
                for (size_type i = 0; i < n; ++i)
                    Data[i] = A.Data[i];
            }
            return *this;
        }

        matrix &operator=(matrix &&A) & noexcept {
            if (this != &A) {
                Data = std::move(A.Data);
                Row = A.Row;
                Col = A.Col;

                A.Data.reset();
                A.Row = A.Col = 0;
            }
            return *this;
        }

        [[nodiscard]] T *data() const { return Data.get(); }

        [[nodiscard]] size_type row() const { return Row; }

        [[nodiscard]] size_type col() const { return Col; }

        [[nodiscard]] matrix<size_type> size() const {
            matrix<size_type> size(1, 2);
            size[0] = Row;
            size[1] = Col;
            return size;
        }

        void reshape(size_type row, size_type col) &{
            auto n = row * col;
            if (n == 0) {
                clear();
                Row = Col = 0;
                return;
            }
            auto np = Row * Col;
            Row = row;
            Col = col;
            if (n == np)
                return;
            Data = std::make_unique<T[]>(n);
        }

        void reshape(matrix<size_type> size) &{ reshape(size[0], size[1]); }

        void clear() &{
            Data.reset();
            Row = Col = 0;
        }

        T &operator()(size_type i, size_type j) { return Data[i * Col + j]; }

        const T &operator()(size_type i, size_type j) const { return Data[i * Col + j]; }

        T &operator[](size_type i) { return Data[i]; }

        const T &operator[](size_type i) const { return Data[i]; }

        // 子矩阵
        [[nodiscard]] matrix sub(size_type i, size_type j, size_type row, size_type col) const {
            auto &A = *this;
            matrix B(row, col);
            for (size_type k = 0; k < row; ++k)
                for (size_type l = 0; l < col; ++l)
                    B(k, l) = A(i + k, j + l);
            return B;
        }

        // 嵌入矩阵
        void replace(size_type i, size_type j, const matrix &B) &{
            auto &A = *this;
            for (size_type k = 0; k < B.Row; ++k)
                for (size_type l = 0; l < B.Col; ++l)
                    A(i + k, j + l) = B(k, l);
        }

        // 矩阵转置
        [[nodiscard]] matrix t() const &{
            auto &A = *this;
            matrix B(Col, Row);
            for (size_type i = 0; i < Row; ++i)
                for (size_type j = 0; j < Col; ++j)
                    B(j, i) = A(i, j);
            return B;
        }

        matrix t() &&{
            auto &&A = *this;
            if (Row == Col) {
                for (size_type i = 0; i < Row; ++i)
                    for (size_type j = i + 1; j < Col; ++j)
                        std::swap(A(i, j), A(j, i));
                return A;
            }
            if (Row <= 1 || Col <= 1) {
                std::swap(Row, Col);
                return A;
            }
            matrix B(Col, Row);
            for (size_type i = 0; i < Row; ++i)
                for (size_type j = 0; j < Col; ++j)
                    B(j, i) = A(i, j);
            return B;
        }

        // 类型转换
        template<class U>
        matrix<U> cast() const &{
            auto &A = *this;
            matrix<U> B(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                B[i] = static_cast<U>(A[i]);
            return B;
        }

        template<class U>
        matrix<U> cast() &&{
            auto &&A = *this;
            auto n = Row * Col;
            if (sizeof(T) == sizeof(U)) {
                for (size_type i = 0; i < n; ++i)
                    A[i] = static_cast<U>(A[i]);
                return A;
            }
            matrix<U> B(Row, Col);
            for (size_type i = 0; i < n; ++i)
                B[i] = static_cast<U>(A[i]);
            return B;
        }

        /* 运算符重载 */
        bool operator==(const matrix &B) const {
            auto &A = *this;
            if (Row != B.Row || Col != B.Col)
                return false;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                if (A[i] != B[i])
                    return false;
            return true;
        }

        matrix operator+(const matrix &B) const &{
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = Data[i] + B[i];
            return C;
        }

        matrix operator-(const matrix &B) const &{
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = Data[i] - B[i];
            return C;
        }

        matrix operator*(const matrix &B) const &{
            // assert A.Row == B.Col
            auto &&A = *this;
            if (A.Row < 4 || A.Col < 4 || B.Col < 4)
                return generate(A, B);
            if (A.Row == A.Col && B.Row == B.Col && !(A.Row & 1))
                return A.Row < 1000 ? Strassen(A, B) : CoppersmithWinograd(A, B);

            // 分块算法
            auto n = std::min(A.Row, A.Col) >> 1;
            if (n & 1) ++n;

            auto A11 = A.sub(0, 0, n, n);
            auto A12 = A.sub(0, n, n, A.Col - n);
            auto A21 = A.sub(n, 0, A.Row - n, n);
            auto A22 = A.sub(n, n, A.Row - n, A.Col - n);

            auto B11 = B.sub(0, 0, n, n);
            auto B12 = B.sub(0, n, n, B.Col - n);
            auto B21 = B.sub(n, 0, B.Row - n, n);
            auto B22 = B.sub(n, n, B.Row - n, B.Col - n);

            matrix C(A.Row, B.Col);
            auto C11 = [&](size_type i, size_type j) -> T & { return C(i, j); };
            auto C12 = [&](size_type i, size_type j) -> T & { return C(i, j + n); };
            auto C21 = [&](size_type i, size_type j) -> T & { return C(i + n, j); };
            auto C22 = [&](size_type i, size_type j) -> T & { return C(i + n, j + n); };

            // C11 = A11 * B11 + A12 * B21
            auto P1 = A11 * B11;
            auto P2 = A12 * B21;
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C11(i, j) = P1(i, j) + P2(i, j);
            // C12 = A11 * B12 + A12 * B22
            P1 = A11 * B12;
            P2 = A12 * B22;
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < B.Col - n; ++j)
                    C12(i, j) = P1(i, j) + P2(i, j);
            // C21 = A21 * B11 + A22 * B21
            P1 = A21 * B11;
            P2 = A22 * B21;
            for (size_type i = 0; i < A.Row - n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C21(i, j) = P1(i, j) + P2(i, j);
            // C22 = A21 * B12 + A22 * B22
            P1 = A21 * B12;
            P2 = A22 * B22;
            for (size_type i = 0; i < A.Row - n; ++i)
                for (size_type j = 0; j < B.Col - n; ++j)
                    C22(i, j) = P1(i, j) + P2(i, j);

            return C;
        }

        matrix operator+(const matrix &B) &&{
            auto &&A = *this;
            A += B;
            return A;
        }

        matrix operator-(const matrix &B) &&{
            auto &&A = *this;
            A -= B;
            return A;
        }

        matrix operator*(const matrix &B) &&{
            // assert A.Row == B.Col
            auto &&A = *this;
            if (A.Row < 4 || A.Col < 4 || B.Col < 4)
                return generate(A, B);
            if (A.Row == A.Col && B.Row == B.Col && !(A.Row & 1))
                return A.Row < 1000 ? Strassen(std::move(A), B) : CoppersmithWinograd(std::move(A), B);

            // 分块算法
            auto n = std::min(A.Row, A.Col) >> 1;
            if (n & 1) ++n;

            auto A11 = A.sub(0, 0, n, n);
            auto A12 = A.sub(0, n, n, A.Col - n);
            auto A21 = A.sub(n, 0, A.Row - n, n);
            auto A22 = A.sub(n, n, A.Row - n, A.Col - n);

            auto B11 = B.sub(0, 0, n, n);
            auto B12 = B.sub(0, n, n, B.Col - n);
            auto B21 = B.sub(n, 0, B.Row - n, n);
            auto B22 = B.sub(n, n, B.Row - n, B.Col - n);

            matrix C;
            if (A.Col != B.Col)
                C = matrix(A.Row, B.Col);
            else {
                C = std::move(A);
                A.Row = C.Row;
                A.Col = C.Col;
            }
            auto C11 = [&](size_type i, size_type j) -> T & { return C(i, j); };
            auto C12 = [&](size_type i, size_type j) -> T & { return C(i, j + n); };
            auto C21 = [&](size_type i, size_type j) -> T & { return C(i + n, j); };
            auto C22 = [&](size_type i, size_type j) -> T & { return C(i + n, j + n); };

            // C11 = A11 * B11 + A12 * B21
            auto P1 = A11 * B11;
            auto P2 = A12 * B21;
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C11(i, j) = P1(i, j) + P2(i, j);
            // C12 = A11 * B12 + A12 * B22
            P1 = A11 * B12;
            P2 = A12 * B22;
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < B.Col - n; ++j)
                    C12(i, j) = P1(i, j) + P2(i, j);
            // C21 = A21 * B11 + A22 * B21
            P1 = A21 * B11;
            P2 = A22 * B21;
            for (size_type i = 0; i < A.Row - n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C21(i, j) = P1(i, j) + P2(i, j);
            // C22 = A21 * B12 + A22 * B22
            P1 = A21 * B12;
            P2 = A22 * B22;
            for (size_type i = 0; i < A.Row - n; ++i)
                for (size_type j = 0; j < B.Col - n; ++j)
                    C22(i, j) = P1(i, j) + P2(i, j);

            return C;
        }

        matrix &operator+=(const matrix &B) {
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                Data[i] = Data[i] + B[i];
            return *this;
        }

        matrix &operator-=(const matrix &B) {
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                Data[i] = Data[i] - B[i];
            return *this;
        }

        matrix &operator*=(const matrix &B) {
            // assert A.Row == B.Col
            auto &A = *this;
            A = std::move(A) * B;
            return A;
        }

        matrix operator+(const T &b) const &{
            auto &A = *this;
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = A[i] + b;
            return C;
        }

        matrix operator-(const T &b) const &{
            auto &A = *this;
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = A[i] - b;
            return C;
        }

        matrix operator*(const T &b) const &{
            auto &A = *this;
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = A[i] * b;
            return C;
        }

        matrix operator/(const T &b) const &{
            // assert b != 0
            auto &A = *this;
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = A[i] / b;
            return C;
        }

        matrix operator+(const T &b) &&{
            auto &&A = *this;
            A += b;
            return A;
        }

        matrix operator-(const T &b) &&{
            auto &&A = *this;
            A -= b;
            return A;
        }

        matrix operator*(const T &b) &&{
            auto &&A = *this;
            A *= b;
            return A;
        }

        matrix operator/(const T &b) &&{
            // assert b != 0
            auto &&A = *this;
            A /= b;
            return A;
        }

        matrix &operator+=(const T &b) {
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = A[i] + b;
            return A;
        }

        matrix &operator-=(const T &b) {
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = A[i] - b;
            return A;
        }

        matrix &operator*=(const T &b) {
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = A[i] * b;
            return A;
        }

        matrix &operator/=(const T &b) {
            // assert b != 0
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = A[i] / b;
            return A;
        }

        matrix &operator=(const T &b) {
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = b;
            return *this;
        }

        matrix operator-() const &{
            auto &A = *this;
            matrix B(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                B[i] = -A[i];
            return B;
        }

        matrix operator-() &&{
            auto &&A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = -A[i];
            return A;
        }

        /* 生成矩阵 */
        // 生成对角矩阵
        static matrix diag(const matrix<T> &A) {
            // assert A.row() == 1 || A.col() == 1
            auto n = A.row();
            if (n == 1) n = A.col();
            matrix<T> B(n, n, 0);
            for (size_type i = 0; i < n; ++i)
                B(i, i) = A[i];
            return B;
        }

        // 取出矩阵的对角元素
        [[nodiscard]] matrix diag() const {
            // assert Row == Col
            auto &A = *this;
            auto &n = Row;
            matrix B(1, n);
            for (size_type i = 0; i < n; ++i)
                B(0, i) = A(i, i);
            return B;
        }

        // 生成单位矩阵
        constexpr static matrix eye(size_type n) {
            matrix<T> A(n, n, 0);
            for (size_type i = 0; i < n; ++i)
                A(i, i) = 1;
            return A;
        }

        // 生成全0矩阵
        constexpr static matrix zeros(size_type row, size_type col) { return matrix<T>(row, col, 0); }

        constexpr static matrix zeros(const matrix<size_type> &size) { return zeros(size[0], size[1]); }

        // 生成全1矩阵
        constexpr static matrix ones(size_type row, size_type col) { return matrix<T>(row, col, 1); }

        constexpr static matrix ones(const matrix<size_type> &size) { return ones(size[0], size[1]); }

        // 生成[0,1]均匀分布的随机矩阵
        static matrix rand(size_type row, size_type col) {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<T> dis(0, 1);
            matrix<T> A(row, col);
            auto n = row * col;
            for (size_type i = 0; i < n; ++i)
                A[i] = dis(gen);
            return A;
        }

        // 生成线性等距的行向量
        static matrix linspace(const T &a, const T &b, size_type n) {
            matrix<T> A(1, n);
            for (size_type i = 0; i < n; ++i)
                A[i] = a + (b - a) * i / (n - 1);
            return A;
        }

        // 生成对数等距的行向量
        static matrix<T> logspace(const T &a, const T &b, size_type n) {
            matrix<T> A(1, n);
            for (size_type i = 0; i < n; ++i)
                A[i] = std::pow(10, a + (b - a) * i / (n - 1));
            return A;
        }

        /* 数学计算 */
        [[nodiscard]] matrix pow(const T &a) const &{
            auto &A = *this;
            matrix B(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                B[i] = std::pow(A[i], a);
            return B;
        }

        matrix pow(const T &a) &&{
            auto &&A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = std::pow(A[i], a);
            return A;
        }

        [[nodiscard]] matrix sqrt() const &{
            auto &A = *this;
            matrix B(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                B[i] = std::sqrt(A[i]);
            return B;
        }

        matrix sqrt() &&{
            auto &&A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = std::sqrt(A[i]);
            return A;
        }

        /* 数值计算 */
        // 内积
        [[nodiscard]] T dot(const matrix &B) const {
            // assert *this is vector && B is vector && Row*Col == B.Row*B.Col
            T sum = 0;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                sum = sum + Data[i] * B[i];
            return sum;
        }

        // 标量乘
        [[nodiscard]] matrix scalar_mul(const matrix &B) const &{
            // assert Row == B.Row && Col == B.Col
            auto &A = *this;
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = A[i] * B[i];
            return C;
        }

        [[nodiscard]] matrix scalar_mul(const matrix &B) &&{
            // assert Row == B.Row && Col == B.Col
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = A[i] * B[i];
            return A;
        }

        // 标量除
        [[nodiscard]] matrix scalar_div(const matrix &B) const &{
            // assert Row == B.Row && Col == B.Col
            // assert for all i, B[i] != 0
            auto &A = *this;
            matrix C(Row, Col);
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                C[i] = A[i] / B[i];
            return C;
        }

        [[nodiscard]] matrix scalar_div(const matrix &B) &&{
            // assert Row == B.Row && Col == B.Col
            // assert for all i, B[i] != 0
            auto &A = *this;
            auto n = Row * Col;
            for (size_type i = 0; i < n; ++i)
                A[i] = A[i] / B[i];
            return A;
        }

        // 求和
        [[nodiscard]] matrix<T> sum() const {
            auto &A = *this;
            if (Row == 1) {
                auto B = zeros(1, 1);
                for (size_type j = 0; j < Col; ++j)
                    B[0] += A[j];
                return B;
            }
            auto B = zeros(1, Col);
            for (size_type i = 0; i < Row; ++i)
                for (size_type j = 0; j < Col; ++j)
                    B[j] += A(i, j);
            return B;
        }

        // 求平均
        [[nodiscard]] matrix<T> mean() const {
            auto &A = *this;
            if (Row == 1) {
                auto B = zeros(1, 1);
                for (size_type j = 0; j < Col; ++j)
                    B[0] += A[j];
                B[0] /= Col;
                return B;
            }
            auto B = zeros(1, Col);
            for (size_type j = 0; j < Col; ++j) {
                for (size_type i = 0; i < Row; ++i)
                    B[j] += A(i, j);
                B[j] /= Row;
            }
            return B;
        }

        // LU分解 A=LU
        std::pair<matrix, matrix> LU() &&{
            // assert Row == Col
            auto n = Row;
            auto L = eye(n);
            auto &&U = *this;
            for (size_type j = 0; j < n - 1; ++j)
                for (size_type i = j + 1; i < n; ++i) {
                    auto &Lij = L(i, j);
                    Lij = U(i, j) / U(j, j);
                    for (size_type k = j; k < n; ++k)
                        U(i, k) = U(i, k) - Lij * U(j, k);
                }
            return {L, U};
        }

        [[nodiscard]] std::pair<matrix, matrix> LU() const &{
            // assert Row == Col
            matrix A(*this);
            return std::move(A).LU();
        }

        // LUP分解 PA=LU
        std::tuple<matrix, matrix, matrix> LUP() &&{
            // assert Row == Col
            auto n = Row;
            auto L = eye(n);
            auto p = std::make_unique<size_type[]>(n);
            for (size_type i = 0; i < n; ++i)
                p[i] = i;
            auto &&U = *this;
            size_type i, j, k;
            for (j = 0; j < n - 1; ++j) {
                // Select i(>=j) that max|uij|
                i = j;
                for (k = j + 1; k < n; ++k)
                    if (std::abs(U(k, j)) > std::abs(U(i, j)))
                        i = k;
                // Interchange rows of U: u(j,j:n) <-> u(i,j:n)
                for (k = j; k < n; ++k)
                    std::swap(U(j, k), U(i, k));
                // Interchange rows of L: l(j,1:j-1) <-> l(i,1:j-1)
                for (k = 0; k < j; ++k)
                    std::swap(L(j, k), L(i, k));
                // Interchange rows of P: p(j,:) <-> p(i,:)
                std::swap(p[j], p[i]);
                for (i = j + 1; i < n; ++i) {
                    auto &Lij = L(i, j);
                    Lij = U(i, j) / U(j, j);
                    for (k = j; k < n; ++k)
                        U(i, k) = U(i, k) - Lij * U(j, k);
                }
            }
            matrix P(n, n, 0);
            for (i = 0; i < n; ++i)
                P(i, p[i]) = 1;
            return {L, U, P};
        }

        [[nodiscard]] std::tuple<matrix, matrix, matrix> LUP() const &{
            // assert Row == Col
            matrix A(*this);
            return std::move(A).LUP();
        }

        // Cholesky分解 A=LL', A是对称正定矩阵
        matrix Cholesky() &&{
            // assert Row == Col
            auto n = Row;
            auto &&L = *this;
            for (size_type j = 0; j < n; ++j) {
                auto &Ljj = L(j, j);
                Ljj = std::sqrt(Ljj);
                for (size_type i = j + 1; i < n; ++i)
                    L(i, j) = L(i, j) / Ljj;
                for (size_type k = j + 1; k < n; ++k)
                    for (size_type i = k; i < n; ++i)
                        L(i, k) = L(i, k) - L(i, j) * L(k, j);
            }
            for (size_type i = 0; i < n; ++i)
                for (size_type j = i + 1; j < n; ++j)
                    L(i, j) = 0;
            return L;
        }

        [[nodiscard]] matrix Cholesky() const &{
            // assert Row == Col
            matrix A(*this);
            return std::move(A).Cholesky();
        }

        // 解线性方程组 Ax=b, A.size()=[n,n], b.size()=[n, m]
        static matrix solve(const std::pair<matrix, matrix> &LU, const matrix &b) {
            // assert L.Row == L.Col == U.Row == U.Col == b.Row
            auto &[L, U] = LU;
            auto n = L.row();
            auto m = b.col();
            // Ly=b
            matrix y;
            y.reshape(b.size());
            for (size_type j = 0; j < n; ++j) {
                for (size_type i = 0; i < m; ++i) {
                    auto &yj = y(j, i);
                    yj = b(j, i);
                    for (size_type k = 0; k < j; ++k)
                        yj -= L(j, k) * y(k, i);
                    yj /= L(j, j);
                }
            }
            // Ux=y
            auto x = std::move(y);
            for (size_type j = n - 1; j < n; --j)
                for (size_type i = 0; i < m; ++i) {
                    auto &xj = x(j, i);
                    for (size_type k = j + 1; k < n; ++k)
                        xj -= U(j, k) * x(k, i);
                    xj /= U(j, j);
                }
            return x;
        }

        static matrix solve(const std::tuple<matrix, matrix, matrix> &LUP, const matrix &b) {
            // assert L.Row == L.Col == U.Row == U.Col == b.Row
            auto &[L, U, P] = LUP;
            // LUx=Pb
            auto Pb = P * b;
            auto LU = std::make_pair(L, U);
            return solve(LU, Pb);
        }

    private:
        std::unique_ptr<T[]> Data;
        size_type Row, Col;

        static matrix generate(const matrix &A, const matrix &B) {
            auto m = A.row(), l = A.col(), n = B.col();
            matrix C(m, n);
            for (size_type i = 0; i < m; ++i)
                for (size_type j = 0; j < n; ++j) {
                    T sum = 0;
                    for (size_type k = 0; k < l; ++k)
                        sum = sum + A(i, k) * B(k, j);
                    C(i, j) = sum;
                }
            return C;
        }

        static void Strassen(const matrix &A, const matrix &B, matrix &C) {
            // assert n == A.Row == A.Col == B.Row == B.Col && !(n & 1)
            auto n = A.row();
            n >>= 1;

            auto A11 = A.sub(0, 0, n, n);
            auto A12 = A.sub(0, n, n, n);
            auto A21 = A.sub(n, 0, n, n);
            auto A22 = A.sub(n, n, n, n);

            auto B11 = B.sub(0, 0, n, n);
            auto B12 = B.sub(0, n, n, n);
            auto B21 = B.sub(n, 0, n, n);
            auto B22 = B.sub(n, n, n, n);

            auto C11 = [&](size_type i, size_type j) -> T & { return C(i, j); };
            auto C12 = [&](size_type i, size_type j) -> T & { return C(i, j + n); };
            auto C21 = [&](size_type i, size_type j) -> T & { return C(i + n, j); };
            auto C22 = [&](size_type i, size_type j) -> T & { return C(i + n, j + n); };

            auto M1 = (A11 + A22) * (B11 + B22);
            auto M2 = (A21 + A22) * B11;
            auto M3 = A11 * (B12 - B22);
            auto M4 = A22 * (B21 - B11);
            auto M5 = (A11 + A12) * B22;
            auto M6 = (A21 - A11) * (B11 + B12);
            auto M7 = (A12 - A22) * (B21 + B22);

            // C11 = M1 + M4 - M5 + M7
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C11(i, j) = M1(i, j) + M4(i, j) - M5(i, j) + M7(i, j);
            // C12 = M3 + M5
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C12(i, j) = M3(i, j) + M5(i, j);
            // C21 = M2 + M4
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C21(i, j) = M2(i, j) + M4(i, j);
            // C22 = M1 - M2 + M3 + M6
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C22(i, j) = M1(i, j) - M2(i, j) + M3(i, j) + M6(i, j);
        }

        static matrix Strassen(const matrix &A, const matrix &B) {
            // assert n == A.Row == A.Col == B.Row == B.Col && !(n & 1)
            auto n = A.row();
            matrix C(n, n);
            Strassen(A, B, C);
            return C;
        }

        static matrix Strassen(matrix &&A, const matrix &B) {
            // assert n == A.Row == A.Col == B.Row == B.Col && !(n & 1)
            Strassen(A, B, A);
            return A;
        }

        static void CoppersmithWinograd(const matrix &A, const matrix &B, matrix &C) {
            // assert n == A.Row == A.Col == B.Row == B.Col && !(n & 1)
            auto n = A.row();
            n >>= 1;

            auto A11 = A.sub(0, 0, n, n);
            auto A12 = A.sub(0, n, n, n);
            auto A21 = A.sub(n, 0, n, n);
            auto A22 = A.sub(n, n, n, n);

            auto B11 = B.sub(0, 0, n, n);
            auto B12 = B.sub(0, n, n, n);
            auto B21 = B.sub(n, 0, n, n);
            auto B22 = B.sub(n, n, n, n);

            auto C11 = [&](size_type i, size_type j) -> T & { return C(i, j); };
            auto C12 = [&](size_type i, size_type j) -> T & { return C(i, j + n); };
            auto C21 = [&](size_type i, size_type j) -> T & { return C(i + n, j); };
            auto C22 = [&](size_type i, size_type j) -> T & { return C(i + n, j + n); };

            auto S1 = A21 + A22;
            auto S2 = S1 - A11;
            auto S3 = A11 - A21;
            auto S4 = A12 - S2;

            auto T1 = B12 - B11;
            auto T2 = B22 - T1;
            auto T3 = B22 - B12;
            auto T4 = T2 - B21;

            auto M1 = A11 * B11;
            auto M2 = A12 * B21;
            auto M3 = S4 * B22;
            auto M4 = A22 * T4;
            auto M5 = S1 * T1;
            auto M6 = S2 * T2;
            auto M7 = S3 * T3;

            auto U2 = M1 + M6;
            auto U3 = U2 + M7;

            // C11 = M1 + M2
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C11(i, j) = M1(i, j) + M2(i, j);
            // C12 = U2 + M5 + M3
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C12(i, j) = U2(i, j) + M5(i, j) + M3(i, j);
            // C21 = U3 - M4
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C21(i, j) = U3(i, j) - M4(i, j);
            // C22 = U3 + M5
            for (size_type i = 0; i < n; ++i)
                for (size_type j = 0; j < n; ++j)
                    C22(i, j) = U3(i, j) + M5(i, j);
        }

        static matrix CoppersmithWinograd(const matrix &A, const matrix &B) {
            // assert n == A.Row == A.Col == B.Row == B.Col && !(n & 1)
            auto n = A.row();
            matrix C(n, n);
            CoppersmithWinograd(A, B, C);
            return C;
        }

        static matrix CoppersmithWinograd(matrix &&A, const matrix &B) {
            // assert n == A.Row == A.Col == B.Row == B.Col && !(n & 1)
            CoppersmithWinograd(A, B, A);
            return A;
        }
    };

/* 运算符重载 */
    template<class T>
    matrix<T> operator+(const T &a, const matrix<T> &A) { return A + a; }

    template<class T>
    matrix<T> operator-(const T &a, const matrix<T> &A) {
        using size_type = typename matrix<T>::size_type;
        matrix<T> B(A.row(), A.col());
        auto n = A.row() * A.col();
        for (size_type i = 0; i < n; ++i)
            B[i] = a - A[i];
        return B;
    }

    template<class T>
    matrix<T> operator*(const T &a, const matrix<T> &A) { return A * a; }

    template<class T>
    matrix<T> operator/(const T &a, const matrix<T> &A) {
        using size_type = typename matrix<T>::size_type;
        matrix<T> B(A.row(), A.col());
        auto n = A.row() * A.col();
        for (size_type i = 0; i < n; ++i)
            B[i] = a / A[i];
        return B;
    }

    template<class T>
    matrix<T> operator/(const T &a, matrix<T> &&A) {
        using size_type = typename matrix<T>::size_type;
        auto n = A.row() * A.col();
        for (size_type i = 0; i < n; ++i)
            A[i] = a / A[i];
        return std::move(A);
    }

    template<class T>
    matrix<T> operator+(const T &a, matrix<T> &&A) { return std::move(A) + a; }

    template<class T>
    matrix<T> operator-(const T &a, matrix<T> &&A) {
        using size_type = typename matrix<T>::size_type;
        auto n = A.row() * A.col();
        for (size_type i = 0; i < n; ++i)
            A[i] = a - A[i];
        return A;
    }

    template<class T>
    matrix<T> operator*(const T &a, matrix<T> &&A) { return std::move(A) * a; }

/* 数学计算 */
    template<class T>
    matrix<T> pow(const T &a, const matrix<T> &A) {
        using size_type = typename matrix<T>::size_type;
        matrix<T> B(A.row(), A.col());
        for (size_type i = 0; i < A.row(); ++i)
            for (size_type j = 0; j < A.col(); ++j)
                B(i, j) = std::pow(a, A(i, j));
        return B;
    }

}// namespace ocean

#endif// MATRIX_HPP
