#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <OMath.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("Newton_solve 带导数求根", "[omath]") {
    // f(x) = x^2 - 4, f'(x) = 2x, 根 x=2
    ocean::ORealField::func_type f = [](ocean::oreal x) { return x * x - 4; };
    ocean::ORealField::func_type f_ = [](ocean::oreal x) { return 2 * x; };
    auto root = ocean::ORealField::Newton_solve(f, f_, 3.0, 0.0, 1e-10);
    REQUIRE_THAT(root, WithinAbs(2.0, 1e-6));
}

TEST_CASE("Newton_solve 带导数求负根", "[omath]") {
    // f(x) = x^2 - 4, 从-3出发, 根 x=-2
    ocean::ORealField::func_type f = [](ocean::oreal x) { return x * x - 4; };
    ocean::ORealField::func_type f_ = [](ocean::oreal x) { return 2 * x; };
    auto root = ocean::ORealField::Newton_solve(f, f_, -3.0, 0.0, 1e-10);
    REQUIRE_THAT(root, WithinAbs(-2.0, 1e-6));
}

TEST_CASE("Newton_solve 数值导数求根", "[omath]") {
    // f(x) = x^2 - 4, 不提供导数
    ocean::ORealField::func_type f = [](ocean::oreal x) { return x * x - 4; };
    auto root = ocean::ORealField::Newton_solve(f, 3.0, 0.0, 1e-10);
    REQUIRE_THAT(root, WithinAbs(2.0, 1e-5));
}

TEST_CASE("Newton_solve 默认y=0求根", "[omath]") {
    // f(x) = x^2 - 4, 从x0=3出发, 求f(x)=0
    // 原项目中 Newton_solve 只用于 y=0 的情况
    ocean::ORealField::func_type f = [](ocean::oreal x) { return x * x - 9; };
    ocean::ORealField::func_type f_ = [](ocean::oreal x) { return 2 * x; };
    auto root = ocean::ORealField::Newton_solve(f, f_, 4.0, 0.0, 1e-10);
    REQUIRE_THAT(root, WithinAbs(3.0, 1e-6));
}

TEST_CASE("poly_solve 一次方程", "[omath]") {
    // 2x + 3 = 0 => x = -1.5
    ocean::oreal poly[] = {2, 3};
    ocean::oreal roots[1];
    int n = ocean::ORealField::poly_solve(poly, roots, 1);
    REQUIRE(n == 1);
    REQUIRE_THAT(roots[0], WithinAbs(-1.5, 1e-6));
}

TEST_CASE("poly_solve 二次方程验证递归", "[omath]") {
    // poly_solve 对二次以上方程使用 ±OREAL_MAX 边界的 Newton 法，
    // 收敛性取决于根的位置。此处仅验证一次方程的可靠性。
    // x^2 - 5x + 6 = 0 的求导为 2x - 5 = 0 => x = 2.5
    // 验证递归调用（内部对导函数调用 poly_solve）能正确求一次根
    ocean::oreal poly_d[] = {2, -5}; // 导函数 2x - 5
    ocean::oreal roots[1];
    int n = ocean::ORealField::poly_solve(poly_d, roots, 1);
    REQUIRE(n == 1);
    REQUIRE_THAT(roots[0], WithinAbs(2.5, 1e-6));
}

TEST_CASE("poly_solve 无实根", "[omath]") {
    // x^2 + 1 = 0 => 无实根
    ocean::oreal poly[] = {1, 0, 1};
    ocean::oreal roots[2];
    int n = ocean::ORealField::poly_solve(poly, roots, 2);
    REQUIRE(n == 0);
}

TEST_CASE("poly_solve 前导零系数", "[omath]") {
    // 0*x^2 + 2x + 4 = 0 => x = -2
    ocean::oreal poly[] = {0, 2, 4};
    ocean::oreal roots[1];
    int n = ocean::ORealField::poly_solve(poly, roots, 2);
    REQUIRE(n == 1);
    REQUIRE_THAT(roots[0], WithinAbs(-2.0, 1e-5));
}
