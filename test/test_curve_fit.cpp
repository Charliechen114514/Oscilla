#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <curve_fit.hpp>

using Catch::Matchers::WithinAbs;

// Helper: verify polynomial coefficients approximately
static void check_poly(const oscilla::math::Matrix<double>& p, std::vector<double> expected, double eps = 1e-6) {
    REQUIRE(p.rows() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
        REQUIRE_THAT(p[i], WithinAbs(expected[i], eps));
}

TEST_CASE("poly_fit linear y=2x+1", "[curve_fit]") {
    // y = 2x + 1 => coefficients [1, 2] (low to high degree)
    oscilla::math::Matrix<double> x = {{0, 1, 2, 3, 4}};
    oscilla::math::Matrix<double> y = {{1, 3, 5, 7, 9}};
    auto p = oscilla::math::poly_fit(x, y, 1);
    REQUIRE(p.rows() == 2);
    REQUIRE_THAT(p[0], WithinAbs(1.0, 1e-8)); // constant term
    REQUIRE_THAT(p[1], WithinAbs(2.0, 1e-8)); // linear term
}

TEST_CASE("poly_fit quadratic y=x^2", "[curve_fit]") {
    oscilla::math::Matrix<double> x = {{0, 1, 2, 3, 4}};
    oscilla::math::Matrix<double> y = {{0, 1, 4, 9, 16}};
    auto p = oscilla::math::poly_fit(x, y, 2);
    REQUIRE(p.rows() == 3);
    REQUIRE_THAT(p[0], WithinAbs(0.0, 1e-8)); // x^0 coefficient
    REQUIRE_THAT(p[1], WithinAbs(0.0, 1e-8)); // x^1 coefficient
    REQUIRE_THAT(p[2], WithinAbs(1.0, 1e-8)); // x^2 coefficient
}

TEST_CASE("poly_val polynomial evaluation", "[curve_fit]") {
    // p(x) = 1 + 2x, p = column vector [1; 2]
    oscilla::math::Matrix<double> p = {{1}, {2}};
    oscilla::math::Matrix<double> x = {{0, 1, 2, 3}};
    auto y = oscilla::math::poly_val(p, x);
    REQUIRE(y.cols() == 4);
    REQUIRE_THAT(y[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(y[1], WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(y[2], WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(y[3], WithinAbs(7.0, 1e-12));
}

TEST_CASE("poly_val quadratic polynomial evaluation", "[curve_fit]") {
    // p(x) = x^2, p = column vector [0; 0; 1]
    oscilla::math::Matrix<double> p = {{0}, {0}, {1}};
    oscilla::math::Matrix<double> x = {{1, 2, 3}};
    auto y = oscilla::math::poly_val(p, x);
    REQUIRE_THAT(y[0], WithinAbs(1.0, 1e-12));
    REQUIRE_THAT(y[1], WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(y[2], WithinAbs(9.0, 1e-12));
}

TEST_CASE("poly_fit + poly_val round-trip verification", "[curve_fit]") {
    // Generate y = 3 + 2x + x^2 data (column vector coefficients)
    oscilla::math::Matrix<double> p_true = {{3}, {2}, {1}};
    oscilla::math::Matrix<double> x = {{0, 1, 2, 3, 4, 5}};
    oscilla::math::Matrix<double> y = oscilla::math::poly_val(p_true, x);
    auto p = oscilla::math::poly_fit(x, y, 2);
    auto y2 = oscilla::math::poly_val(p, x);
    // y2 should approximately equal y
    for (std::size_t i = 0; i < 6; ++i)
        REQUIRE_THAT(y2[i], WithinAbs(y[i], 1e-8));
}

TEST_CASE("poly_fit constrained fitting", "[curve_fit]") {
    // Data points: (0,0), (1,3), (2,8), (3,15)
    // Constraint: must pass through (1,3)
    oscilla::math::Matrix<double> x = {{0, 1, 2, 3}};
    oscilla::math::Matrix<double> y = {{0, 3, 8, 15}};
    oscilla::math::Matrix<double> xf = {{1}};
    oscilla::math::Matrix<double> yf = {{3}};
    auto p = oscilla::math::poly_fit(x, y, 2, xf, yf);
    // Verify constraint point x=1 gives y~3
    oscilla::math::Matrix<double> xval = {{1}};
    auto yval = oscilla::math::poly_val(p, xval);
    REQUIRE_THAT(yval[0], WithinAbs(3.0, 1e-6));
}
