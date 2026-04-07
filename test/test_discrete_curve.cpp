#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <discrete_curve.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("DiscreteCurve default constructor", "[discrete_curve]") {
    oscilla::math::DiscreteCurve<double> c;
    // Default construction should not crash
}

TEST_CASE("DiscreteCurve initializer list constructor", "[discrete_curve]") {
    oscilla::math::DiscreteCurve<double> c = {{0, 0}, {1, 1}, {2, 0}};
    // Should not crash
}

TEST_CASE("DiscreteCurve two intersecting line segments", "[discrete_curve]") {
    oscilla::math::DiscreteCurve<double> c1 = {{0, 0}, {2, 2}};
    oscilla::math::DiscreteCurve<double> c2 = {{0, 2}, {2, 0}};
    auto p = c1.cross(c2);
    REQUIRE(p.has_value());
    REQUIRE_THAT(p->first, WithinAbs(1.0, 1e-6));
    REQUIRE_THAT(p->second, WithinAbs(1.0, 1e-6));
}

TEST_CASE("DiscreteCurve two non-intersecting line segments", "[discrete_curve]") {
    oscilla::math::DiscreteCurve<double> c1 = {{0, 0}, {1, 1}};
    oscilla::math::DiscreteCurve<double> c2 = {{3, 3}, {4, 4}};
    auto p = c1.cross(c2);
    REQUIRE_FALSE(p.has_value());
}

TEST_CASE("DiscreteCurve parallel lines", "[discrete_curve]") {
    oscilla::math::DiscreteCurve<double> c1 = {{0, 0}, {2, 0}};
    oscilla::math::DiscreteCurve<double> c2 = {{0, 1}, {2, 1}};
    auto p = c1.cross(c2);
    REQUIRE_FALSE(p.has_value());
}

TEST_CASE("DiscreteCurve multi-point curves intersecting", "[discrete_curve]") {
    // Curve 1: V-shape (0,0) -> (1,1) -> (2,0)
    oscilla::math::DiscreteCurve<double> c1 = {{0, 0}, {1, 1}, {2, 0}};
    // Curve 2: inverted V-shape (0,1) -> (1,0) -> (2,1)
    oscilla::math::DiscreteCurve<double> c2 = {{0, 1}, {1, 0}, {2, 1}};
    auto p = c1.cross(c2);
    REQUIRE(p.has_value());
    REQUIRE_THAT(p->first, WithinAbs(0.5, 1e-4));
    REQUIRE_THAT(p->second, WithinAbs(0.5, 1e-4));
}

TEST_CASE("DiscreteCurve multi-point curves non-intersecting", "[discrete_curve]") {
    oscilla::math::DiscreteCurve<double> c1 = {{0, 0}, {1, 0}, {2, 0}};
    oscilla::math::DiscreteCurve<double> c2 = {{0, 5}, {1, 5}, {2, 5}};
    auto p = c1.cross(c2);
    REQUIRE_FALSE(p.has_value());
}

TEST_CASE("DiscreteCurve endpoint tolerance test", "[discrete_curve]") {
    // Two segments meeting at an endpoint
    oscilla::math::DiscreteCurve<double> c1 = {{0, 0}, {1, 1}};
    oscilla::math::DiscreteCurve<double> c2 = {{1, 1}, {2, 0}};
    auto p = c1.cross(c2);
    // (1,1) is the endpoint of c1 and the start of c2
    REQUIRE(p.has_value());
}
