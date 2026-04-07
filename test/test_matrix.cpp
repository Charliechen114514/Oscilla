#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <matrix.hpp>

using Catch::Matchers::WithinAbs;

// Helper: compare two matrices for approximate equality
static bool mat_approx(const oscilla::math::Matrix<double>& A, const oscilla::math::Matrix<double>& B, double eps = 1e-9) {
    if (A.rows() != B.rows() || A.cols() != B.cols()) return false;
    for (std::size_t i = 0; i < A.rows(); ++i)
        for (std::size_t j = 0; j < A.cols(); ++j)
            if (std::abs(A(i, j) - B(i, j)) > eps) return false;
    return true;
}

// ==================== Constructors ====================

TEST_CASE("Matrix default constructor", "[matrix]") {
    oscilla::math::Matrix<double> m;
    REQUIRE(m.rows() == 0);
    REQUIRE(m.cols() == 0);
}

TEST_CASE("Matrix sized constructor", "[matrix]") {
    oscilla::math::Matrix<double> m(3, 4);
    REQUIRE(m.rows() == 3);
    REQUIRE(m.cols() == 4);
}

TEST_CASE("Matrix fill constructor", "[matrix]") {
    oscilla::math::Matrix<double> m(2, 3, 7.0);
    REQUIRE(m.rows() == 2);
    REQUIRE(m.cols() == 3);
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(m[i], WithinAbs(7.0, 1e-12));
}

TEST_CASE("Matrix initializer list constructor", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2, 3}, {4, 5, 6}};
    REQUIRE(m.rows() == 2);
    REQUIRE(m.cols() == 3);
    REQUIRE_THAT(m(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m(0, 2), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(m(1, 1), WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(m(1, 2), WithinAbs(6.0, 1e-12));
}

TEST_CASE("Matrix initializer list unequal rows zero-padded", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2}, {3}};
    REQUIRE(m.rows() == 2);
    REQUIRE(m.cols() == 2);
    REQUIRE_THAT(m(1, 1), WithinAbs(0.0, 1e-12));
}

// ==================== Copy/Move control ====================

TEST_CASE("Matrix copy constructor", "[matrix]") {
    oscilla::math::Matrix<double> m1 = {{1, 2}, {3, 4}};
    auto m2(m1);
    REQUIRE(m2.rows() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m2(1, 1), WithinAbs(4.0, 1e-12));
    // Modify m2 does not affect m1
    m2(0, 0) = 99;
    REQUIRE_THAT(m1(0, 0), WithinAbs(1.0, 1e-12));
}

TEST_CASE("Matrix move constructor", "[matrix]") {
    oscilla::math::Matrix<double> m1 = {{1, 2}, {3, 4}};
    auto m2(std::move(m1));
    REQUIRE(m2.rows() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
}

TEST_CASE("Matrix copy assignment", "[matrix]") {
    oscilla::math::Matrix<double> m1 = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> m2;
    m2 = m1;
    REQUIRE(m2.rows() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
}

TEST_CASE("Matrix move assignment", "[matrix]") {
    oscilla::math::Matrix<double> m1 = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> m2;
    m2 = std::move(m1);
    REQUIRE(m2.rows() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
}

// ==================== Accessors ====================

TEST_CASE("Matrix size()", "[matrix]") {
    oscilla::math::Matrix<double> m(3, 5);
    auto s = m.size();
    REQUIRE(s[0] == 3);
    REQUIRE(s[1] == 5);
}

TEST_CASE("Matrix data() pointer", "[matrix]") {
    oscilla::math::Matrix<double> m(2, 2);
    REQUIRE(m.data() != nullptr);
}

TEST_CASE("Matrix operator() access and modify", "[matrix]") {
    oscilla::math::Matrix<double> m(2, 2, 0.0);
    m(0, 1) = 42.0;
    REQUIRE_THAT(m(0, 1), WithinAbs(42.0, 1e-12));
}

TEST_CASE("Matrix operator[] linear access", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2}, {3, 4}};
    REQUIRE_THAT(m[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m[1], WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(m[2], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(m[3], WithinAbs(4.0, 1e-12));
}

// ==================== reshape / clear ====================

TEST_CASE("Matrix reshape", "[matrix]") {
    oscilla::math::Matrix<double> m(2, 3);
    m.reshape(3, 2);
    REQUIRE(m.rows() == 3);
    REQUIRE(m.cols() == 2);
}

TEST_CASE("Matrix reshape same size no realloc", "[matrix]") {
    oscilla::math::Matrix<double> m(2, 3, 5.0);
    m.reshape(3, 2); // same 6 elements
    REQUIRE(m.rows() == 3);
    REQUIRE(m.cols() == 2);
}

TEST_CASE("Matrix reshape(0,0) clears", "[matrix]") {
    oscilla::math::Matrix<double> m(2, 3);
    m.reshape(0, 0);
    REQUIRE(m.rows() == 0);
    REQUIRE(m.cols() == 0);
}

TEST_CASE("Matrix clear", "[matrix]") {
    oscilla::math::Matrix<double> m(3, 4, 1.0);
    m.clear();
    REQUIRE(m.rows() == 0);
    REQUIRE(m.cols() == 0);
}

// ==================== sub / replace ====================

TEST_CASE("Matrix sub submatrix", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    auto s = m.sub(1, 1, 2, 2);
    REQUIRE(s.rows() == 2);
    REQUIRE(s.cols() == 2);
    REQUIRE_THAT(s(0, 0), WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(s(0, 1), WithinAbs(6.0, 1e-12));
    REQUIRE_THAT(s(1, 0), WithinAbs(8.0, 1e-12));
    REQUIRE_THAT(s(1, 1), WithinAbs(9.0, 1e-12));
}

TEST_CASE("Matrix replace embed", "[matrix]") {
    oscilla::math::Matrix<double> m(3, 3, 0.0);
    oscilla::math::Matrix<double> b = {{1, 2}, {3, 4}};
    m.replace(1, 1, b);
    REQUIRE_THAT(m(1, 1), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m(1, 2), WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(m(2, 1), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(m(2, 2), WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(m(0, 0), WithinAbs(0.0, 1e-12));
}

// ==================== Transpose ====================

TEST_CASE("Matrix transpose() const&", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2, 3}, {4, 5, 6}};
    auto mt = m.transpose();
    REQUIRE(mt.rows() == 3);
    REQUIRE(mt.cols() == 2);
    REQUIRE_THAT(mt(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(mt(2, 1), WithinAbs(6.0, 1e-12));
}

TEST_CASE("Matrix transpose() && square in-place", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2}, {3, 4}};
    auto mt = std::move(m).transpose();
    REQUIRE_THAT(mt(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(mt(0, 1), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(mt(1, 0), WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(mt(1, 1), WithinAbs(4.0, 1e-12));
}

// ==================== Type conversion ====================

TEST_CASE("Matrix cast type conversion", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1.5, 2.7}, {3.3, 4.9}};
    auto mi = m.cast<int>();
    REQUIRE(mi(0, 0) == 1);
    REQUIRE(mi(0, 1) == 2);
    REQUIRE(mi(1, 0) == 3);
    REQUIRE(mi(1, 1) == 4);
}

// ==================== Comparison ====================

TEST_CASE("Matrix operator==", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> b = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> c = {{1, 2}, {3, 5}};
    REQUIRE(a == b);
    REQUIRE(!(a == c));
}

TEST_CASE("Matrix operator== different sizes", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2);
    oscilla::math::Matrix<double> b(2, 3);
    REQUIRE(!(a == b));
}

// ==================== Matrix arithmetic ====================

TEST_CASE("Matrix matrix addition", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> b = {{5, 6}, {7, 8}};
    auto c = a + b;
    REQUIRE_THAT(c(0, 0), WithinAbs(6.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(12.0, 1e-12));
}

TEST_CASE("Matrix matrix subtraction", "[matrix]") {
    oscilla::math::Matrix<double> a = {{5, 6}, {7, 8}};
    oscilla::math::Matrix<double> b = {{1, 2}, {3, 4}};
    auto c = a - b;
    REQUIRE_THAT(c(0, 0), WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(4.0, 1e-12));
}

TEST_CASE("Matrix matrix multiplication small", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> b = {{5, 6}, {7, 8}};
    auto c = a * b;
    // [1*5+2*7, 1*6+2*8] = [19, 22]
    // [3*5+4*7, 3*6+4*8] = [43, 50]
    REQUIRE_THAT(c(0, 0), WithinAbs(19.0, 1e-12));
    REQUIRE_THAT(c(0, 1), WithinAbs(22.0, 1e-12));
    REQUIRE_THAT(c(1, 0), WithinAbs(43.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(50.0, 1e-12));
}

TEST_CASE("Matrix matrix multiplication non-square", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2, 3}};    // 1x3
    oscilla::math::Matrix<double> b = {{4}, {5}, {6}}; // 3x1
    auto c = a * b;                                     // 1x1
    REQUIRE(c.rows() == 1);
    REQUIRE(c.cols() == 1);
    REQUIRE_THAT(c[0], WithinAbs(32.0, 1e-12));
}

TEST_CASE("Matrix matrix multiplication Strassen (4x4)", "[matrix]") {
    // 4x4 square, even dimension, uses Strassen path
    oscilla::math::Matrix<double> a = oscilla::math::Matrix<double>::identity(4) * 2.0;
    oscilla::math::Matrix<double> b = oscilla::math::Matrix<double>::identity(4) * 3.0;
    auto c = a * b;
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            REQUIRE_THAT(c(i, j), WithinAbs(i == j ? 6.0 : 0.0, 1e-9));
}

TEST_CASE("Matrix compound assignment +=", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}, {3, 4}};
    oscilla::math::Matrix<double> b = {{10, 20}, {30, 40}};
    a += b;
    REQUIRE_THAT(a(0, 0), WithinAbs(11.0, 1e-12));
    REQUIRE_THAT(a(1, 1), WithinAbs(44.0, 1e-12));
}

TEST_CASE("Matrix compound assignment -=", "[matrix]") {
    oscilla::math::Matrix<double> a = {{11, 22}, {33, 44}};
    oscilla::math::Matrix<double> b = {{1, 2}, {3, 4}};
    a -= b;
    REQUIRE_THAT(a(0, 0), WithinAbs(10.0, 1e-12));
    REQUIRE_THAT(a(1, 1), WithinAbs(40.0, 1e-12));
}

TEST_CASE("Matrix compound assignment *=", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 0}, {0, 1}};
    oscilla::math::Matrix<double> b = {{2, 0}, {0, 2}};
    a *= b;
    REQUIRE_THAT(a(0, 0), WithinAbs(2.0, 1e-12));
}

// ==================== Scalar operations ====================

TEST_CASE("Matrix scalar addition", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}, {3, 4}};
    auto c = a + 10.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(11.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(14.0, 1e-12));
}

TEST_CASE("Matrix scalar subtraction", "[matrix]") {
    oscilla::math::Matrix<double> a = {{10, 20}, {30, 40}};
    auto c = a - 5.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(5.0, 1e-12));
}

TEST_CASE("Matrix scalar multiplication", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}, {3, 4}};
    auto c = a * 3.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(12.0, 1e-12));
}

TEST_CASE("Matrix scalar division", "[matrix]") {
    oscilla::math::Matrix<double> a = {{10, 20}, {30, 40}};
    auto c = a / 10.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(4.0, 1e-12));
}

TEST_CASE("Matrix scalar compound assignment +=", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 1.0);
    a += 5.0;
    REQUIRE_THAT(a[0], WithinAbs(6.0, 1e-12));
}

TEST_CASE("Matrix scalar compound assignment -=", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 10.0);
    a -= 3.0;
    REQUIRE_THAT(a[0], WithinAbs(7.0, 1e-12));
}

TEST_CASE("Matrix scalar compound assignment *=", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 2.0);
    a *= 5.0;
    REQUIRE_THAT(a[0], WithinAbs(10.0, 1e-12));
}

TEST_CASE("Matrix scalar compound assignment /=", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 10.0);
    a /= 2.0;
    REQUIRE_THAT(a[0], WithinAbs(5.0, 1e-12));
}

TEST_CASE("Matrix assign scalar operator=(T)", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2);
    a = 7.0;
    for (std::size_t i = 0; i < 4; ++i)
        REQUIRE_THAT(a[i], WithinAbs(7.0, 1e-12));
}

// ==================== Reverse scalar operations (free functions) ====================

TEST_CASE("Matrix a+A reverse scalar add", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 1.0);
    auto c = 10.0 + a;
    REQUIRE_THAT(c[0], WithinAbs(11.0, 1e-12));
}

TEST_CASE("Matrix a-A reverse scalar sub", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 3.0);
    auto c = 10.0 - a;
    REQUIRE_THAT(c[0], WithinAbs(7.0, 1e-12));
}

TEST_CASE("Matrix a*A reverse scalar mul", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 3.0);
    auto c = 5.0 * a;
    REQUIRE_THAT(c[0], WithinAbs(15.0, 1e-12));
}

TEST_CASE("Matrix a/A reverse scalar div", "[matrix]") {
    oscilla::math::Matrix<double> a(2, 2, 2.0);
    auto c = 10.0 / a;
    REQUIRE_THAT(c[0], WithinAbs(5.0, 1e-12));
}

// ==================== Unary negation ====================

TEST_CASE("Matrix unary negation const&", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, -2}, {3, -4}};
    auto c = -a;
    REQUIRE_THAT(c(0, 0), WithinAbs(-1.0, 1e-12));
    REQUIRE_THAT(c(0, 1), WithinAbs(2.0, 1e-12));
}

TEST_CASE("Matrix unary negation &&", "[matrix]") {
    auto c = -oscilla::math::Matrix<double>(2, 2, 3.0);
    REQUIRE_THAT(c[0], WithinAbs(-3.0, 1e-12));
}

// ==================== Static factories ====================

TEST_CASE("Matrix identity (eye)", "[matrix]") {
    auto m = oscilla::math::Matrix<double>::identity(3);
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j)
            REQUIRE_THAT(m(i, j), WithinAbs(i == j ? 1.0 : 0.0, 1e-12));
}

TEST_CASE("Matrix zeros", "[matrix]") {
    auto m = oscilla::math::Matrix<double>::zeros(2, 3);
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(m[i], WithinAbs(0.0, 1e-12));
}

TEST_CASE("Matrix ones", "[matrix]") {
    auto m = oscilla::math::Matrix<double>::ones(2, 3);
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(m[i], WithinAbs(1.0, 1e-12));
}

TEST_CASE("Matrix rand random range", "[matrix]") {
    auto m = oscilla::math::Matrix<double>::rand(10, 10);
    for (std::size_t i = 0; i < 100; ++i) {
        REQUIRE(m[i] >= 0.0);
        REQUIRE(m[i] <= 1.0);
    }
}

TEST_CASE("Matrix diag from vector", "[matrix]") {
    oscilla::math::Matrix<double> v = {{1, 2, 3}};
    auto d = oscilla::math::Matrix<double>::diag(v);
    REQUIRE(d.rows() == 3);
    REQUIRE(d.cols() == 3);
    REQUIRE_THAT(d(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(d(1, 1), WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(d(2, 2), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(d(0, 1), WithinAbs(0.0, 1e-12));
}

TEST_CASE("Matrix diag extract diagonal", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2}, {3, 4}};
    auto d = m.diag();
    REQUIRE(d.rows() == 1);
    REQUIRE(d.cols() == 2);
    REQUIRE_THAT(d[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(d[1], WithinAbs(4.0, 1e-12));
}

TEST_CASE("Matrix linspace", "[matrix]") {
    auto m = oscilla::math::Matrix<double>::linspace(0.0, 1.0, 5);
    REQUIRE(m.cols() == 5);
    REQUIRE_THAT(m[0], WithinAbs(0.0, 1e-12));
    REQUIRE_THAT(m[4], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m[2], WithinAbs(0.5, 1e-12));
}

TEST_CASE("Matrix logspace", "[matrix]") {
    auto m = oscilla::math::Matrix<double>::logspace(0.0, 3.0, 4);
    REQUIRE(m.cols() == 4);
    REQUIRE_THAT(m[0], WithinAbs(1.0, 1e-12));    // 10^0
    REQUIRE_THAT(m[3], WithinAbs(1000.0, 1e-9));   // 10^3
}

// ==================== Math methods ====================

TEST_CASE("Matrix pow element-wise", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2, 3}};
    auto r = m.pow(2.0);
    REQUIRE_THAT(r[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(r[1], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(r[2], WithinAbs(9.0, 1e-12));
}

TEST_CASE("Matrix sqrt element-wise", "[matrix]") {
    oscilla::math::Matrix<double> m = {{4, 9, 16}};
    auto r = m.sqrt();
    REQUIRE_THAT(r[0], WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(r[1], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(r[2], WithinAbs(4.0, 1e-12));
}

TEST_CASE("Matrix dot inner product", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2, 3}};
    oscilla::math::Matrix<double> b = {{4, 5, 6}};
    REQUIRE_THAT(a.dot(b), WithinAbs(32.0, 1e-12));
}

TEST_CASE("Matrix scalar_mul element-wise", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2}};
    oscilla::math::Matrix<double> b = {{3, 4}};
    auto c = a.scalar_mul(b);
    REQUIRE_THAT(c[0], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c[1], WithinAbs(8.0, 1e-12));
}

TEST_CASE("Matrix scalar_div element-wise", "[matrix]") {
    oscilla::math::Matrix<double> a = {{6, 8}};
    oscilla::math::Matrix<double> b = {{2, 4}};
    auto c = a.scalar_div(b);
    REQUIRE_THAT(c[0], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c[1], WithinAbs(2.0, 1e-12));
}

// ==================== Reductions ====================

TEST_CASE("Matrix sum column-wise", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2}, {3, 4}};
    auto s = m.sum();
    REQUIRE(s.cols() == 2);
    REQUIRE_THAT(s[0], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(s[1], WithinAbs(6.0, 1e-12));
}

TEST_CASE("Matrix sum row vector", "[matrix]") {
    oscilla::math::Matrix<double> m = {{1, 2, 3}};
    auto s = m.sum();
    REQUIRE_THAT(s[0], WithinAbs(6.0, 1e-12));
}

TEST_CASE("Matrix mean column-wise", "[matrix]") {
    oscilla::math::Matrix<double> m = {{2, 4}, {6, 8}};
    auto avg = m.mean();
    REQUIRE_THAT(avg[0], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(avg[1], WithinAbs(6.0, 1e-12));
}

// ==================== Decompositions ====================

TEST_CASE("Matrix LU decomposition", "[matrix]") {
    oscilla::math::Matrix<double> a = {{2, 1}, {1, 3}};
    auto [L, U] = a.lu();
    // Verify A == L*U
    auto LU = L * U;
    REQUIRE(mat_approx(a, LU));
    // L is lower triangular with unit diagonal
    REQUIRE_THAT(L(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(L(1, 1), WithinAbs(1.0, 1e-12));
}

TEST_CASE("Matrix LUP decomposition", "[matrix]") {
    oscilla::math::Matrix<double> a = {{2, 1, 1}, {4, 3, 3}, {8, 7, 9}};
    auto [L, U, P] = a.lup();
    // Verify PA == LU
    auto PA = P * a;
    auto LU = L * U;
    REQUIRE(mat_approx(PA, LU));
}

TEST_CASE("Matrix Cholesky decomposition", "[matrix]") {
    // Symmetric positive-definite matrix
    oscilla::math::Matrix<double> a = {{4, 2}, {2, 3}};
    auto L = a.cholesky();
    // Verify A == L * L^T
    auto LLT = L * L.transpose();
    REQUIRE(mat_approx(a, LLT));
    // L is lower triangular
    REQUIRE_THAT(L(0, 1), WithinAbs(0.0, 1e-12));
}

// ==================== Solvers ====================

TEST_CASE("Matrix solve(LU, b)", "[matrix]") {
    // 2x + y = 5, x + 3y = 10 => x=1, y=3
    oscilla::math::Matrix<double> a = {{2, 1}, {1, 3}};
    oscilla::math::Matrix<double> b = {{5}, {10}};
    auto lu = a.lu();
    auto x = oscilla::math::Matrix<double>::solve(lu, b);
    REQUIRE_THAT(x[0], WithinAbs(1.0, 1e-9));
    REQUIRE_THAT(x[1], WithinAbs(3.0, 1e-9));
}

TEST_CASE("Matrix solve(LUP, b)", "[matrix]") {
    oscilla::math::Matrix<double> a = {{2, 1, 1}, {4, 3, 3}, {8, 7, 9}};
    oscilla::math::Matrix<double> b = {{1}, {1}, {1}};
    auto lup = a.lup();
    auto x = oscilla::math::Matrix<double>::solve(lup, b);
    // Verify Ax == b
    auto Ax = a * x;
    REQUIRE(mat_approx(Ax, b, 1e-8));
}

TEST_CASE("Matrix solve 3x3 exact verification", "[matrix]") {
    oscilla::math::Matrix<double> a = {{1, 2, 3}, {2, 5, 3}, {1, 0, 8}};
    oscilla::math::Matrix<double> b = {{1}, {0}, {-2}};
    auto lup = a.lup();
    auto x = oscilla::math::Matrix<double>::solve(lup, b);
    auto Ax = a * x;
    REQUIRE(mat_approx(Ax, b, 1e-8));
}

// ==================== Free functions ====================

TEST_CASE("pow(base, Matrix) scalar-base power", "[matrix]") {
    oscilla::math::Matrix<double> exp = {{0, 1, 2}};
    auto r = oscilla::math::pow(2.0, exp);
    REQUIRE_THAT(r[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(r[1], WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(r[2], WithinAbs(4.0, 1e-12));
}
