#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <matrix.hpp>

using Catch::Matchers::WithinAbs;

// 辅助：比较两个矩阵是否近似相等
static bool mat_approx(const ocean::matrix<double> &A, const ocean::matrix<double> &B, double eps = 1e-9) {
    if (A.row() != B.row() || A.col() != B.col()) return false;
    for (std::size_t i = 0; i < A.row(); ++i)
        for (std::size_t j = 0; j < A.col(); ++j)
            if (std::abs(A(i, j) - B(i, j)) > eps) return false;
    return true;
}

// ==================== 构造函数 ====================

TEST_CASE("matrix 默认构造", "[matrix]") {
    ocean::matrix<double> m;
    REQUIRE(m.row() == 0);
    REQUIRE(m.col() == 0);
}

TEST_CASE("matrix 带大小构造", "[matrix]") {
    ocean::matrix<double> m(3, 4);
    REQUIRE(m.row() == 3);
    REQUIRE(m.col() == 4);
}

TEST_CASE("matrix 填充构造", "[matrix]") {
    ocean::matrix<double> m(2, 3, 7.0);
    REQUIRE(m.row() == 2);
    REQUIRE(m.col() == 3);
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(m[i], WithinAbs(7.0, 1e-12));
}

TEST_CASE("matrix 初始化列表构造", "[matrix]") {
    ocean::matrix<double> m = {{1, 2, 3}, {4, 5, 6}};
    REQUIRE(m.row() == 2);
    REQUIRE(m.col() == 3);
    REQUIRE_THAT(m(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m(0, 2), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(m(1, 1), WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(m(1, 2), WithinAbs(6.0, 1e-12));
}

TEST_CASE("matrix 初始化列表 不等长填充零", "[matrix]") {
    ocean::matrix<double> m = {{1, 2}, {3}};
    REQUIRE(m.row() == 2);
    REQUIRE(m.col() == 2);
    REQUIRE_THAT(m(1, 1), WithinAbs(0.0, 1e-12));
}

// ==================== 拷贝控制 ====================

TEST_CASE("matrix 拷贝构造", "[matrix]") {
    ocean::matrix<double> m1 = {{1, 2}, {3, 4}};
    auto m2(m1);
    REQUIRE(m2.row() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m2(1, 1), WithinAbs(4.0, 1e-12));
    // 修改 m2 不影响 m1
    m2(0, 0) = 99;
    REQUIRE_THAT(m1(0, 0), WithinAbs(1.0, 1e-12));
}

TEST_CASE("matrix 移动构造", "[matrix]") {
    ocean::matrix<double> m1 = {{1, 2}, {3, 4}};
    auto m2(std::move(m1));
    REQUIRE(m2.row() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
}

TEST_CASE("matrix 拷贝赋值", "[matrix]") {
    ocean::matrix<double> m1 = {{1, 2}, {3, 4}};
    ocean::matrix<double> m2;
    m2 = m1;
    REQUIRE(m2.row() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
}

TEST_CASE("matrix 移动赋值", "[matrix]") {
    ocean::matrix<double> m1 = {{1, 2}, {3, 4}};
    ocean::matrix<double> m2;
    m2 = std::move(m1);
    REQUIRE(m2.row() == 2);
    REQUIRE_THAT(m2(0, 0), WithinAbs(1.0, 1e-12));
}

// ==================== 访问器 ====================

TEST_CASE("matrix size()", "[matrix]") {
    ocean::matrix<double> m(3, 5);
    auto s = m.size();
    REQUIRE(s[0] == 3);
    REQUIRE(s[1] == 5);
}

TEST_CASE("matrix data() 指针", "[matrix]") {
    ocean::matrix<double> m(2, 2);
    REQUIRE(m.data() != nullptr);
}

TEST_CASE("matrix operator() 访问和修改", "[matrix]") {
    ocean::matrix<double> m(2, 2, 0.0);
    m(0, 1) = 42.0;
    REQUIRE_THAT(m(0, 1), WithinAbs(42.0, 1e-12));
}

TEST_CASE("matrix operator[] 线性访问", "[matrix]") {
    ocean::matrix<double> m = {{1, 2}, {3, 4}};
    REQUIRE_THAT(m[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m[1], WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(m[2], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(m[3], WithinAbs(4.0, 1e-12));
}

// ==================== reshape / clear ====================

TEST_CASE("matrix reshape", "[matrix]") {
    ocean::matrix<double> m(2, 3);
    m.reshape(3, 2);
    REQUIRE(m.row() == 3);
    REQUIRE(m.col() == 2);
}

TEST_CASE("matrix reshape 相同大小不重新分配", "[matrix]") {
    ocean::matrix<double> m(2, 3, 5.0);
    m.reshape(3, 2); // 同样6个元素
    REQUIRE(m.row() == 3);
    REQUIRE(m.col() == 2);
}

TEST_CASE("matrix reshape(0,0) 清空", "[matrix]") {
    ocean::matrix<double> m(2, 3);
    m.reshape(0, 0);
    REQUIRE(m.row() == 0);
    REQUIRE(m.col() == 0);
}

TEST_CASE("matrix clear", "[matrix]") {
    ocean::matrix<double> m(3, 4, 1.0);
    m.clear();
    REQUIRE(m.row() == 0);
    REQUIRE(m.col() == 0);
}

// ==================== sub / replace ====================

TEST_CASE("matrix sub 子矩阵", "[matrix]") {
    ocean::matrix<double> m = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    auto s = m.sub(1, 1, 2, 2);
    REQUIRE(s.row() == 2);
    REQUIRE(s.col() == 2);
    REQUIRE_THAT(s(0, 0), WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(s(0, 1), WithinAbs(6.0, 1e-12));
    REQUIRE_THAT(s(1, 0), WithinAbs(8.0, 1e-12));
    REQUIRE_THAT(s(1, 1), WithinAbs(9.0, 1e-12));
}

TEST_CASE("matrix replace 嵌入", "[matrix]") {
    ocean::matrix<double> m(3, 3, 0.0);
    ocean::matrix<double> b = {{1, 2}, {3, 4}};
    m.replace(1, 1, b);
    REQUIRE_THAT(m(1, 1), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m(1, 2), WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(m(2, 1), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(m(2, 2), WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(m(0, 0), WithinAbs(0.0, 1e-12));
}

// ==================== 转置 ====================

TEST_CASE("matrix t() const& 转置", "[matrix]") {
    ocean::matrix<double> m = {{1, 2, 3}, {4, 5, 6}};
    auto mt = m.t();
    REQUIRE(mt.row() == 3);
    REQUIRE(mt.col() == 2);
    REQUIRE_THAT(mt(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(mt(2, 1), WithinAbs(6.0, 1e-12));
}

TEST_CASE("matrix t() && 方阵原地转置", "[matrix]") {
    ocean::matrix<double> m = {{1, 2}, {3, 4}};
    auto mt = std::move(m).t();
    REQUIRE_THAT(mt(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(mt(0, 1), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(mt(1, 0), WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(mt(1, 1), WithinAbs(4.0, 1e-12));
}

// ==================== 类型转换 ====================

TEST_CASE("matrix cast 类型转换", "[matrix]") {
    ocean::matrix<double> m = {{1.5, 2.7}, {3.3, 4.9}};
    auto mi = m.cast<int>();
    REQUIRE(mi(0, 0) == 1);
    REQUIRE(mi(0, 1) == 2);
    REQUIRE(mi(1, 0) == 3);
    REQUIRE(mi(1, 1) == 4);
}

// ==================== 比较 ====================

TEST_CASE("matrix operator==", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}, {3, 4}};
    ocean::matrix<double> b = {{1, 2}, {3, 4}};
    ocean::matrix<double> c = {{1, 2}, {3, 5}};
    REQUIRE(a == b);
    REQUIRE(!(a == c));
}

TEST_CASE("matrix operator== 不同大小", "[matrix]") {
    ocean::matrix<double> a(2, 2);
    ocean::matrix<double> b(2, 3);
    REQUIRE(!(a == b));
}

// ==================== 矩阵算术 ====================

TEST_CASE("matrix 矩阵加法", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}, {3, 4}};
    ocean::matrix<double> b = {{5, 6}, {7, 8}};
    auto c = a + b;
    REQUIRE_THAT(c(0, 0), WithinAbs(6.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(12.0, 1e-12));
}

TEST_CASE("matrix 矩阵减法", "[matrix]") {
    ocean::matrix<double> a = {{5, 6}, {7, 8}};
    ocean::matrix<double> b = {{1, 2}, {3, 4}};
    auto c = a - b;
    REQUIRE_THAT(c(0, 0), WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(4.0, 1e-12));
}

TEST_CASE("matrix 矩阵乘法 小矩阵", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}, {3, 4}};
    ocean::matrix<double> b = {{5, 6}, {7, 8}};
    auto c = a * b;
    // [1*5+2*7, 1*6+2*8] = [19, 22]
    // [3*5+4*7, 3*6+4*8] = [43, 50]
    REQUIRE_THAT(c(0, 0), WithinAbs(19.0, 1e-12));
    REQUIRE_THAT(c(0, 1), WithinAbs(22.0, 1e-12));
    REQUIRE_THAT(c(1, 0), WithinAbs(43.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(50.0, 1e-12));
}

TEST_CASE("matrix 矩阵乘法 非方阵", "[matrix]") {
    ocean::matrix<double> a = {{1, 2, 3}};    // 1x3
    ocean::matrix<double> b = {{4}, {5}, {6}}; // 3x1
    auto c = a * b;                              // 1x1
    REQUIRE(c.row() == 1);
    REQUIRE(c.col() == 1);
    REQUIRE_THAT(c[0], WithinAbs(32.0, 1e-12));
}

TEST_CASE("matrix 矩阵乘法 Strassen (4x4)", "[matrix]") {
    // 4x4方阵，偶数维，走Strassen路径
    ocean::matrix<double> a = ocean::matrix<double>::eye(4) * 2.0;
    ocean::matrix<double> b = ocean::matrix<double>::eye(4) * 3.0;
    auto c = a * b;
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            REQUIRE_THAT(c(i, j), WithinAbs(i == j ? 6.0 : 0.0, 1e-9));
}

TEST_CASE("matrix 复合赋值 +=", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}, {3, 4}};
    ocean::matrix<double> b = {{10, 20}, {30, 40}};
    a += b;
    REQUIRE_THAT(a(0, 0), WithinAbs(11.0, 1e-12));
    REQUIRE_THAT(a(1, 1), WithinAbs(44.0, 1e-12));
}

TEST_CASE("matrix 复合赋值 -=", "[matrix]") {
    ocean::matrix<double> a = {{11, 22}, {33, 44}};
    ocean::matrix<double> b = {{1, 2}, {3, 4}};
    a -= b;
    REQUIRE_THAT(a(0, 0), WithinAbs(10.0, 1e-12));
    REQUIRE_THAT(a(1, 1), WithinAbs(40.0, 1e-12));
}

TEST_CASE("matrix 复合赋值 *=", "[matrix]") {
    ocean::matrix<double> a = {{1, 0}, {0, 1}};
    ocean::matrix<double> b = {{2, 0}, {0, 2}};
    a *= b;
    REQUIRE_THAT(a(0, 0), WithinAbs(2.0, 1e-12));
}

// ==================== 标量运算 ====================

TEST_CASE("matrix 标量加法", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}, {3, 4}};
    auto c = a + 10.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(11.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(14.0, 1e-12));
}

TEST_CASE("matrix 标量减法", "[matrix]") {
    ocean::matrix<double> a = {{10, 20}, {30, 40}};
    auto c = a - 5.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(5.0, 1e-12));
}

TEST_CASE("matrix 标量乘法", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}, {3, 4}};
    auto c = a * 3.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(12.0, 1e-12));
}

TEST_CASE("matrix 标量除法", "[matrix]") {
    ocean::matrix<double> a = {{10, 20}, {30, 40}};
    auto c = a / 10.0;
    REQUIRE_THAT(c(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(c(1, 1), WithinAbs(4.0, 1e-12));
}

TEST_CASE("matrix 标量复合赋值 +=", "[matrix]") {
    ocean::matrix<double> a(2, 2, 1.0);
    a += 5.0;
    REQUIRE_THAT(a[0], WithinAbs(6.0, 1e-12));
}

TEST_CASE("matrix 标量复合赋值 -=", "[matrix]") {
    ocean::matrix<double> a(2, 2, 10.0);
    a -= 3.0;
    REQUIRE_THAT(a[0], WithinAbs(7.0, 1e-12));
}

TEST_CASE("matrix 标量复合赋值 *=", "[matrix]") {
    ocean::matrix<double> a(2, 2, 2.0);
    a *= 5.0;
    REQUIRE_THAT(a[0], WithinAbs(10.0, 1e-12));
}

TEST_CASE("matrix 标量复合赋值 /=", "[matrix]") {
    ocean::matrix<double> a(2, 2, 10.0);
    a /= 2.0;
    REQUIRE_THAT(a[0], WithinAbs(5.0, 1e-12));
}

TEST_CASE("matrix 赋值标量 operator=(T)", "[matrix]") {
    ocean::matrix<double> a(2, 2);
    a = 7.0;
    for (std::size_t i = 0; i < 4; ++i)
        REQUIRE_THAT(a[i], WithinAbs(7.0, 1e-12));
}

// ==================== 反向标量运算（自由函数） ====================

TEST_CASE("matrix a+A 反向标量加", "[matrix]") {
    ocean::matrix<double> a(2, 2, 1.0);
    auto c = 10.0 + a;
    REQUIRE_THAT(c[0], WithinAbs(11.0, 1e-12));
}

TEST_CASE("matrix a-A 反向标量减", "[matrix]") {
    ocean::matrix<double> a(2, 2, 3.0);
    auto c = 10.0 - a;
    REQUIRE_THAT(c[0], WithinAbs(7.0, 1e-12));
}

TEST_CASE("matrix a*A 反向标量乘", "[matrix]") {
    ocean::matrix<double> a(2, 2, 3.0);
    auto c = 5.0 * a;
    REQUIRE_THAT(c[0], WithinAbs(15.0, 1e-12));
}

TEST_CASE("matrix a/A 反向标量除", "[matrix]") {
    ocean::matrix<double> a(2, 2, 2.0);
    auto c = 10.0 / a;
    REQUIRE_THAT(c[0], WithinAbs(5.0, 1e-12));
}

// ==================== 一元负号 ====================

TEST_CASE("matrix 一元负号 const&", "[matrix]") {
    ocean::matrix<double> a = {{1, -2}, {3, -4}};
    auto c = -a;
    REQUIRE_THAT(c(0, 0), WithinAbs(-1.0, 1e-12));
    REQUIRE_THAT(c(0, 1), WithinAbs(2.0, 1e-12));
}

TEST_CASE("matrix 一元负号 &&", "[matrix]") {
    auto c = -ocean::matrix<double>(2, 2, 3.0);
    REQUIRE_THAT(c[0], WithinAbs(-3.0, 1e-12));
}

// ==================== 静态工厂 ====================

TEST_CASE("matrix eye 单位矩阵", "[matrix]") {
    auto m = ocean::matrix<double>::eye(3);
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j)
            REQUIRE_THAT(m(i, j), WithinAbs(i == j ? 1.0 : 0.0, 1e-12));
}

TEST_CASE("matrix zeros 零矩阵", "[matrix]") {
    auto m = ocean::matrix<double>::zeros(2, 3);
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(m[i], WithinAbs(0.0, 1e-12));
}

TEST_CASE("matrix ones 全1矩阵", "[matrix]") {
    auto m = ocean::matrix<double>::ones(2, 3);
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(m[i], WithinAbs(1.0, 1e-12));
}

TEST_CASE("matrix rand 随机矩阵范围", "[matrix]") {
    auto m = ocean::matrix<double>::rand(10, 10);
    for (std::size_t i = 0; i < 100; ++i) {
        REQUIRE(m[i] >= 0.0);
        REQUIRE(m[i] <= 1.0);
    }
}

TEST_CASE("matrix diag 向量生成对角矩阵", "[matrix]") {
    ocean::matrix<double> v = {{1, 2, 3}};
    auto d = ocean::matrix<double>::diag(v);
    REQUIRE(d.row() == 3);
    REQUIRE(d.col() == 3);
    REQUIRE_THAT(d(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(d(1, 1), WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(d(2, 2), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(d(0, 1), WithinAbs(0.0, 1e-12));
}

TEST_CASE("matrix diag 取对角元素", "[matrix]") {
    ocean::matrix<double> m = {{1, 2}, {3, 4}};
    auto d = m.diag();
    REQUIRE(d.row() == 1);
    REQUIRE(d.col() == 2);
    REQUIRE_THAT(d[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(d[1], WithinAbs(4.0, 1e-12));
}

TEST_CASE("matrix linspace 线性等距", "[matrix]") {
    auto m = ocean::matrix<double>::linspace(0.0, 1.0, 5);
    REQUIRE(m.col() == 5);
    REQUIRE_THAT(m[0], WithinAbs(0.0, 1e-12));
    REQUIRE_THAT(m[4], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(m[2], WithinAbs(0.5, 1e-12));
}

TEST_CASE("matrix logspace 对数等距", "[matrix]") {
    auto m = ocean::matrix<double>::logspace(0.0, 3.0, 4);
    REQUIRE(m.col() == 4);
    REQUIRE_THAT(m[0], WithinAbs(1.0, 1e-12));    // 10^0
    REQUIRE_THAT(m[3], WithinAbs(1000.0, 1e-9));   // 10^3
}

// ==================== 数学方法 ====================

TEST_CASE("matrix pow 元素幂", "[matrix]") {
    ocean::matrix<double> m = {{1, 2, 3}};
    auto r = m.pow(2.0);
    REQUIRE_THAT(r[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(r[1], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(r[2], WithinAbs(9.0, 1e-12));
}

TEST_CASE("matrix sqrt 元素平方根", "[matrix]") {
    ocean::matrix<double> m = {{4, 9, 16}};
    auto r = m.sqrt();
    REQUIRE_THAT(r[0], WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(r[1], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(r[2], WithinAbs(4.0, 1e-12));
}

TEST_CASE("matrix dot 内积", "[matrix]") {
    ocean::matrix<double> a = {{1, 2, 3}};
    ocean::matrix<double> b = {{4, 5, 6}};
    REQUIRE_THAT(a.dot(b), WithinAbs(32.0, 1e-12));
}

TEST_CASE("matrix scalar_mul 元素乘", "[matrix]") {
    ocean::matrix<double> a = {{1, 2}};
    ocean::matrix<double> b = {{3, 4}};
    auto c = a.scalar_mul(b);
    REQUIRE_THAT(c[0], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c[1], WithinAbs(8.0, 1e-12));
}

TEST_CASE("matrix scalar_div 元素除", "[matrix]") {
    ocean::matrix<double> a = {{6, 8}};
    ocean::matrix<double> b = {{2, 4}};
    auto c = a.scalar_div(b);
    REQUIRE_THAT(c[0], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c[1], WithinAbs(2.0, 1e-12));
}

// ==================== 规约运算 ====================

TEST_CASE("matrix sum 列求和", "[matrix]") {
    ocean::matrix<double> m = {{1, 2}, {3, 4}};
    auto s = m.sum();
    REQUIRE(s.col() == 2);
    REQUIRE_THAT(s[0], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(s[1], WithinAbs(6.0, 1e-12));
}

TEST_CASE("matrix sum 行向量", "[matrix]") {
    ocean::matrix<double> m = {{1, 2, 3}};
    auto s = m.sum();
    REQUIRE_THAT(s[0], WithinAbs(6.0, 1e-12));
}

TEST_CASE("matrix mean 列均值", "[matrix]") {
    ocean::matrix<double> m = {{2, 4}, {6, 8}};
    auto avg = m.mean();
    REQUIRE_THAT(avg[0], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(avg[1], WithinAbs(6.0, 1e-12));
}

// ==================== 分解 ====================

TEST_CASE("matrix LU 分解", "[matrix]") {
    ocean::matrix<double> a = {{2, 1}, {1, 3}};
    auto [L, U] = a.LU();
    // 验证 A == L*U
    auto LU = L * U;
    REQUIRE(mat_approx(a, LU));
    // L 是下三角，对角线为1
    REQUIRE_THAT(L(0, 0), WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(L(1, 1), WithinAbs(1.0, 1e-12));
}

TEST_CASE("matrix LUP 分解", "[matrix]") {
    ocean::matrix<double> a = {{2, 1, 1}, {4, 3, 3}, {8, 7, 9}};
    auto [L, U, P] = a.LUP();
    // 验证 PA == LU
    auto PA = P * a;
    auto LU = L * U;
    REQUIRE(mat_approx(PA, LU));
}

TEST_CASE("matrix Cholesky 分解", "[matrix]") {
    // 对称正定矩阵
    ocean::matrix<double> a = {{4, 2}, {2, 3}};
    auto L = a.Cholesky();
    // 验证 A == L * L^T
    auto LLT = L * L.t();
    REQUIRE(mat_approx(a, LLT));
    // L 是下三角
    REQUIRE_THAT(L(0, 1), WithinAbs(0.0, 1e-12));
}

// ==================== 求解器 ====================

TEST_CASE("matrix solve(LU, b)", "[matrix]") {
    // 2x + y = 5, x + 3y = 10 => x=1, y=3
    ocean::matrix<double> a = {{2, 1}, {1, 3}};
    ocean::matrix<double> b = {{5}, {10}};
    auto lu = a.LU();
    auto x = ocean::matrix<double>::solve(lu, b);
    REQUIRE_THAT(x[0], WithinAbs(1.0, 1e-9));
    REQUIRE_THAT(x[1], WithinAbs(3.0, 1e-9));
}

TEST_CASE("matrix solve(LUP, b)", "[matrix]") {
    ocean::matrix<double> a = {{2, 1, 1}, {4, 3, 3}, {8, 7, 9}};
    ocean::matrix<double> b = {{1}, {1}, {1}};
    auto lup = a.LUP();
    auto x = ocean::matrix<double>::solve(lup, b);
    // 验证 Ax == b
    auto Ax = a * x;
    REQUIRE(mat_approx(Ax, b, 1e-8));
}

TEST_CASE("matrix solve 3x3 精确验证", "[matrix]") {
    ocean::matrix<double> a = {{1, 2, 3}, {2, 5, 3}, {1, 0, 8}};
    ocean::matrix<double> b = {{1}, {0}, {-2}};
    auto lup = a.LUP();
    auto x = ocean::matrix<double>::solve(lup, b);
    auto Ax = a * x;
    REQUIRE(mat_approx(Ax, b, 1e-8));
}

// ==================== 自由函数 ====================

TEST_CASE("pow(a, matrix) 底数为标量的幂", "[matrix]") {
    ocean::matrix<double> exp = {{0, 1, 2}};
    auto r = ocean::pow(2.0, exp);
    REQUIRE_THAT(r[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(r[1], WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(r[2], WithinAbs(4.0, 1e-12));
}
