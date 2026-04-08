#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <discrete_curve.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("discrete_curve 默认构造", "[discrete_curve]") {
    ocean::discrete_curve<double> c;
    // 默认构造应该不崩溃
}

TEST_CASE("discrete_curve 初始化列表构造", "[discrete_curve]") {
    ocean::discrete_curve<double> c = {{0, 0}, {1, 1}, {2, 0}};
    // 不崩溃即可
}

TEST_CASE("discrete_curve 两条相交线段", "[discrete_curve]") {
    ocean::discrete_curve<double> c1 = {{0, 0}, {2, 2}};
    ocean::discrete_curve<double> c2 = {{0, 2}, {2, 0}};
    auto p = c1.cross(c2);
    REQUIRE(p != nullptr);
    REQUIRE_THAT(p->first, WithinAbs(1.0, 1e-6));
    REQUIRE_THAT(p->second, WithinAbs(1.0, 1e-6));
}

TEST_CASE("discrete_curve 两条不相交线段", "[discrete_curve]") {
    ocean::discrete_curve<double> c1 = {{0, 0}, {1, 1}};
    ocean::discrete_curve<double> c2 = {{3, 3}, {4, 4}};
    auto p = c1.cross(c2);
    REQUIRE(p == nullptr);
}

TEST_CASE("discrete_curve 平行线段", "[discrete_curve]") {
    ocean::discrete_curve<double> c1 = {{0, 0}, {2, 0}};
    ocean::discrete_curve<double> c2 = {{0, 1}, {2, 1}};
    auto p = c1.cross(c2);
    REQUIRE(p == nullptr);
}

TEST_CASE("discrete_curve 多点曲线相交", "[discrete_curve]") {
    // 曲线1: V字形 (0,0) -> (1,1) -> (2,0)
    ocean::discrete_curve<double> c1 = {{0, 0}, {1, 1}, {2, 0}};
    // 曲线2: 倒V字形 (0,1) -> (1,0) -> (2,1)
    ocean::discrete_curve<double> c2 = {{0, 1}, {1, 0}, {2, 1}};
    auto p = c1.cross(c2);
    REQUIRE(p != nullptr);
    REQUIRE_THAT(p->first, WithinAbs(0.5, 1e-4));
    REQUIRE_THAT(p->second, WithinAbs(0.5, 1e-4));
}

TEST_CASE("discrete_curve 多点曲线不相交", "[discrete_curve]") {
    ocean::discrete_curve<double> c1 = {{0, 0}, {1, 0}, {2, 0}};
    ocean::discrete_curve<double> c2 = {{0, 5}, {1, 5}, {2, 5}};
    auto p = c1.cross(c2);
    REQUIRE(p == nullptr);
}

TEST_CASE("discrete_curve 误差容限", "[discrete_curve]") {
    // 两条几乎在边界相交的线段
    ocean::discrete_curve<double> c1 = {{0, 0}, {1, 1}};
    ocean::discrete_curve<double> c2 = {{1, 1}, {2, 0}};
    auto p = c1.cross(c2);
    // (1,1) 是 c1 的端点也是 c2 的端点
    REQUIRE(p != nullptr);
}
