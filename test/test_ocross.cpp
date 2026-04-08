#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <OCross.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("OPoint 默认构造", "[ocross]") {
    ocean::OPoint p;
    // 应该不崩溃
}

TEST_CASE("OPoint 带参构造", "[ocross]") {
    ocean::OPoint p(1.5, 2.5);
    REQUIRE_THAT(p.x, WithinAbs(1.5, 1e-12));
    REQUIRE_THAT(p.y, WithinAbs(2.5, 1e-12));
}

TEST_CASE("cross 相交曲线", "[ocross]") {
    std::vector<ocean::OPoint> curve1 = {{0, 0}, {2, 2}};
    std::vector<ocean::OPoint> curve2 = {{0, 2}, {2, 0}};
    auto p = ocean::cross(curve1, curve2);
    REQUIRE_THAT(p.x, WithinAbs(1.0, 1e-6));
    REQUIRE_THAT(p.y, WithinAbs(1.0, 1e-6));
}

TEST_CASE("cross 直线相交", "[ocross]") {
    std::vector<ocean::OPoint> curve1 = {{0, 0}, {2, 2}};
    std::vector<ocean::OPoint> curve2 = {{0, 2}, {2, 0}};
    auto p = ocean::cross(curve1, curve2);
    REQUIRE_THAT(p.x, WithinAbs(1.0, 1e-6));
    REQUIRE_THAT(p.y, WithinAbs(1.0, 1e-6));
}
