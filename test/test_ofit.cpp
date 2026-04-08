#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <OFit.hpp>

using Catch::Matchers::WithinAbs;

// 辅助：验证多项式系数近似
static void check_poly(const ocean::matrix<double> &p, std::vector<double> expected, double eps = 1e-6) {
    REQUIRE(p.row() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
        REQUIRE_THAT(p[i], WithinAbs(expected[i], eps));
}

TEST_CASE("polyfit 线性拟合 y=2x+1", "[ofit]") {
    // y = 2x + 1 => 系数 [1, 2] (从低次到高次)
    ocean::matrix<double> x = {{0, 1, 2, 3, 4}};
    ocean::matrix<double> y = {{1, 3, 5, 7, 9}};
    auto p = ocean::polyfit(x, y, 1);
    REQUIRE(p.row() == 2);
    REQUIRE_THAT(p[0], WithinAbs(1.0, 1e-8)); // 常数项
    REQUIRE_THAT(p[1], WithinAbs(2.0, 1e-8)); // 一次项
}

TEST_CASE("polyfit 二次拟合 y=x^2", "[ofit]") {
    ocean::matrix<double> x = {{0, 1, 2, 3, 4}};
    ocean::matrix<double> y = {{0, 1, 4, 9, 16}};
    auto p = ocean::polyfit(x, y, 2);
    REQUIRE(p.row() == 3);
    REQUIRE_THAT(p[0], WithinAbs(0.0, 1e-8)); // x^0 系数
    REQUIRE_THAT(p[1], WithinAbs(0.0, 1e-8)); // x^1 系数
    REQUIRE_THAT(p[2], WithinAbs(1.0, 1e-8)); // x^2 系数
}

TEST_CASE("polyval 多项式求值", "[ofit]") {
    // p(x) = 1 + 2x, p = 列向量 [1; 2]
    ocean::matrix<double> p = {{1}, {2}};
    ocean::matrix<double> x = {{0, 1, 2, 3}};
    auto y = ocean::polyval(p, x);
    REQUIRE(y.col() == 4);
    REQUIRE_THAT(y[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(y[1], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(y[2], WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(y[3], WithinAbs(7.0, 1e-12));
}

TEST_CASE("polyval 二次多项式求值", "[ofit]") {
    // p(x) = x^2, p = 列向量 [0; 0; 1]
    ocean::matrix<double> p = {{0}, {0}, {1}};
    ocean::matrix<double> x = {{1, 2, 3}};
    auto y = ocean::polyval(p, x);
    REQUIRE_THAT(y[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(y[1], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(y[2], WithinAbs(9.0, 1e-12));
}

TEST_CASE("polyfit + polyval 往返验证", "[ofit]") {
    // 生成 y = 3 + 2x + x^2 的数据（用列向量系数）
    ocean::matrix<double> p_true = {{3}, {2}, {1}};
    ocean::matrix<double> x = {{0, 1, 2, 3, 4, 5}};
    ocean::matrix<double> y = ocean::polyval(p_true, x);
    auto p = ocean::polyfit(x, y, 2);
    auto y2 = ocean::polyval(p, x);
    // y2 应该和 y 近似相等
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(y2[i], WithinAbs(y[i], 1e-8));
}

TEST_CASE("polyfit 带约束的拟合", "[ofit]") {
    // 数据点: (0,0), (1,3), (2,8), (3,15)
    // 约束: 必须经过 (1,3)
    ocean::matrix<double> x = {{0, 1, 2, 3}};
    ocean::matrix<double> y = {{0, 3, 8, 15}};
    ocean::matrix<double> xf = {{1}};
    ocean::matrix<double> yf = {{3}};
    auto p = ocean::polyfit(x, y, 2, xf, yf);
    // 验证约束点 x=1 处 y≈3
    ocean::matrix<double> xval = {{1}};
    auto yval = ocean::polyval(p, xval);
    REQUIRE_THAT(yval[0], WithinAbs(3.0, 1e-6));
}
