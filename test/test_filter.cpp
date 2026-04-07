#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <filter.hpp>

using Catch::Matchers::WithinAbs;

// ==================== IdentityFilter ====================

TEST_CASE("IdentityFilter passthrough", "[filter]") {
    oscilla::math::IdentityFilter<double> f;
    REQUIRE(f.type() == oscilla::math::FilterType::None);
    f.fill(0.0);
    f.push(42.0);
    REQUIRE_THAT(f.get(), WithinAbs(42.0, 1e-12));
}

TEST_CASE("IdentityFilter multiple pushes", "[filter]") {
    oscilla::math::IdentityFilter<double> f;
    f.fill(0.0);
    f.push(1.0);
    REQUIRE_THAT(f.get(), WithinAbs(1.0, 1e-12));
    f.push(2.0);
    REQUIRE_THAT(f.get(), WithinAbs(2.0, 1e-12));
}

// ==================== ButterworthFilter ====================

TEST_CASE("ButterworthFilter default constructor", "[filter]") {
    oscilla::math::ButterworthFilter<double> f;
    REQUIRE(f.length() == 5); // N+1 = 5
    REQUIRE(f.order() == 4);  // N = 4
    REQUIRE(f.type() == oscilla::math::FilterType::LowPass);
}

TEST_CASE("ButterworthFilter with cutoff frequency", "[filter]") {
    oscilla::math::ButterworthFilter<double> f(0.5);
    // Should not crash
}

TEST_CASE("ButterworthFilter low frequency band wc<=0.1", "[filter]") {
    oscilla::math::ButterworthFilter<double> f(0.05);
    f.fill(0.0);
    // Input DC signal = 1.0
    for (int i = 0; i < 10; ++i)
        f.push(1.0);
    auto y = f.get();
    // Low-pass filter, DC signal should mostly pass through
    REQUIRE(std::abs(y - 1.0) < 0.5);
}

TEST_CASE("ButterworthFilter mid frequency band wc=0.5", "[filter]") {
    oscilla::math::ButterworthFilter<double> f(0.5);
    f.fill(0.0);
    for (int i = 0; i < 10; ++i)
        f.push(1.0);
    auto y = f.get();
    // Low-pass wc=0.5, DC should pass through
    REQUIRE(std::abs(y - 1.0) < 0.5);
}

TEST_CASE("ButterworthFilter high frequency band wc>0.8", "[filter]") {
    oscilla::math::ButterworthFilter<double> f(0.9);
    f.fill(0.0);
    for (int i = 0; i < 10; ++i)
        f.push(1.0);
    auto y = f.get();
    REQUIRE(std::isfinite(y));
}

TEST_CASE("ButterworthFilter all 9 frequency bands no crash", "[filter]") {
    double wcs[] = {0.05, 0.15, 0.25, 0.35, 0.45, 0.55, 0.65, 0.75, 0.85};
    for (auto wc : wcs) {
        oscilla::math::ButterworthFilter<double> f(wc);
        f.fill(0.0);
        for (int i = 0; i < 5; ++i)
            f.push(1.0);
        auto y = f.get();
        REQUIRE(std::isfinite(y));
    }
}

TEST_CASE("ButterworthFilter set dynamic cutoff change", "[filter]") {
    oscilla::math::ButterworthFilter<double> f;
    f.set(0.3);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("ButterworthFilter low-pass attenuates high-frequency signal", "[filter]") {
    // Use low cutoff, high-frequency alternating signal should be attenuated
    oscilla::math::ButterworthFilter<double> f(0.1);
    f.fill(0.0);
    // Alternating signal: +1, -1, +1, -1 ...
    for (int i = 0; i < 20; ++i)
        f.push((i % 2 == 0) ? 1.0 : -1.0);
    auto y = f.get();
    // Low-pass filter should drive high-freq alternating signal toward 0
    REQUIRE(std::abs(y) < 1.0);
}

// ==================== KalmanFilter ====================

TEST_CASE("KalmanFilter default constructor", "[filter]") {
    oscilla::math::KalmanFilter<double> f;
    // Base class DigitalFilter(2) defaults to LowPass
    REQUIRE(f.type() == oscilla::math::FilterType::LowPass);
}

TEST_CASE("KalmanFilter with parameters", "[filter]") {
    oscilla::math::KalmanFilter<double> f(0.1, 5);
    f.fill(0.0);
    f.push(10.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("KalmanFilter constant signal filtering", "[filter]") {
    oscilla::math::KalmanFilter<double> f(0.01, 5);
    f.fill(5.0);
    for (int i = 0; i < 20; ++i)
        f.push(5.0);
    auto y = f.get();
    // Constant signal, filtered output should be close to 5.0
    REQUIRE_THAT(y, WithinAbs(5.0, 0.5));
}

TEST_CASE("KalmanFilter set reconfigure", "[filter]") {
    oscilla::math::KalmanFilter<double> f;
    f.set(0.1, 10);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("KalmanFilter resize", "[filter]") {
    oscilla::math::KalmanFilter<double> f(0.1, 5);
    f.resize(15);
    // Should not crash
}

// ==================== OptimizedKalmanFilter ====================

TEST_CASE("OptimizedKalmanFilter constructor", "[filter]") {
    oscilla::math::OptimizedKalmanFilter<double> f(0.1, 0.3, 5);
    // Constructor should not crash
}

TEST_CASE("OptimizedKalmanFilter constant signal", "[filter]") {
    oscilla::math::OptimizedKalmanFilter<double> f(0.01, 0.3, 5);
    f.fill(5.0);
    for (int i = 0; i < 20; ++i)
        f.push(5.0);
    auto y = f.get();
    REQUIRE(std::isfinite(y));
}

TEST_CASE("OptimizedKalmanFilter set reconfigure", "[filter]") {
    oscilla::math::OptimizedKalmanFilter<double> f(0.1, 0.5, 10);
    f.set(0.05, 0.3, 8);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("OptimizedKalmanFilter fill", "[filter]") {
    oscilla::math::OptimizedKalmanFilter<double> f(0.1, 0.3, 5);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}
