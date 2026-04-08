#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <OFilter.hpp>

using Catch::Matchers::WithinAbs;

// ==================== ONoneFilter ====================

TEST_CASE("ONoneFilter 直通滤波器", "[ofilter]") {
    ocean::ONoneFilter<double> f;
    REQUIRE(f.type() == ocean::OFilterType_None);
    f.fill(0.0);
    f.push(42.0);
    REQUIRE_THAT(f.get(), WithinAbs(42.0, 1e-12));
}

TEST_CASE("ONoneFilter 多次推送", "[ofilter]") {
    ocean::ONoneFilter<double> f;
    f.fill(0.0);
    f.push(1.0);
    REQUIRE_THAT(f.get(), WithinAbs(1.0, 1e-12));
    f.push(2.0);
    REQUIRE_THAT(f.get(), WithinAbs(2.0, 1e-12));
}

// ==================== OButterworthFilter ====================

TEST_CASE("OButterworthFilter 默认构造", "[ofilter]") {
    ocean::OButterworthFilter<double> f;
    REQUIRE(f.length() == 5); // N+1 = 5
    REQUIRE(f.order() == 4);  // N = 4
    REQUIRE(f.type() == ocean::OFilterType_LowPass);
}

TEST_CASE("OButterworthFilter 带截止频率构造", "[ofilter]") {
    ocean::OButterworthFilter<double> f(0.5);
    // 不崩溃
}

TEST_CASE("OButterworthFilter 低频带 wc<=0.1", "[ofilter]") {
    ocean::OButterworthFilter<double> f(0.05);
    f.fill(0.0);
    // 输入直流信号=1.0
    for (int i = 0; i < 10; ++i)
        f.push(1.0);
    auto y = f.get();
    // 低通滤波器，直流信号应该基本通过
    REQUIRE(std::abs(y - 1.0) < 0.5);
}

TEST_CASE("OButterworthFilter 中频带 wc=0.5", "[ofilter]") {
    ocean::OButterworthFilter<double> f(0.5);
    f.fill(0.0);
    for (int i = 0; i < 10; ++i)
        f.push(1.0);
    auto y = f.get();
    // 低通 wc=0.5，直流应该通过
    REQUIRE(std::abs(y - 1.0) < 0.5);
}

TEST_CASE("OButterworthFilter 高频带 wc>0.8", "[ofilter]") {
    ocean::OButterworthFilter<double> f(0.9);
    f.fill(0.0);
    for (int i = 0; i < 10; ++i)
        f.push(1.0);
    auto y = f.get();
    REQUIRE(std::isfinite(y));
}

TEST_CASE("OButterworthFilter 所有9个频段不崩溃", "[ofilter]") {
    double wcs[] = {0.05, 0.15, 0.25, 0.35, 0.45, 0.55, 0.65, 0.75, 0.85};
    for (auto wc : wcs) {
        ocean::OButterworthFilter<double> f(wc);
        f.fill(0.0);
        for (int i = 0; i < 5; ++i)
            f.push(1.0);
        auto y = f.get();
        REQUIRE(std::isfinite(y));
    }
}

TEST_CASE("OButterworthFilter set 动态修改截止频率", "[ofilter]") {
    ocean::OButterworthFilter<double> f;
    f.set(0.3);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("OButterworthFilter 低通衰减高频信号", "[ofilter]") {
    // 用较低截止频率，高频交替信号应被衰减
    ocean::OButterworthFilter<double> f(0.1);
    f.fill(0.0);
    // 交替信号: +1, -1, +1, -1 ...
    for (int i = 0; i < 20; ++i)
        f.push((i % 2 == 0) ? 1.0 : -1.0);
    auto y = f.get();
    // 低通滤波器应使高频交替信号趋近0
    REQUIRE(std::abs(y) < 1.0);
}

// ==================== OKalmanFilter ====================

TEST_CASE("OKalmanFilter 默认构造", "[ofilter]") {
    ocean::OKalmanFilter<double> f;
    // 基类 ODigitalFilter(2) 默认 type=LowPass
    REQUIRE(f.type() == ocean::OFilterType_LowPass);
}

TEST_CASE("OKalmanFilter 带参数构造", "[ofilter]") {
    ocean::OKalmanFilter<double> f(0.1, 5);
    f.fill(0.0);
    f.push(10.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("OKalmanFilter 恒定信号滤波", "[ofilter]") {
    ocean::OKalmanFilter<double> f(0.01, 5);
    f.fill(5.0);
    for (int i = 0; i < 20; ++i)
        f.push(5.0);
    auto y = f.get();
    // 恒定信号，滤波后应接近5.0
    REQUIRE_THAT(y, WithinAbs(5.0, 0.5));
}

TEST_CASE("OKalmanFilter set 重新配置", "[ofilter]") {
    ocean::OKalmanFilter<double> f;
    f.set(0.1, 10);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("OKalmanFilter resize", "[ofilter]") {
    ocean::OKalmanFilter<double> f(0.1, 5);
    f.resize(15);
    // 不崩溃即可
}

// ==================== OOKalmanFilter ====================

TEST_CASE("OOKalmanFilter 构造", "[ofilter]") {
    ocean::OOKalmanFilter<double> f(0.1, 0.3, 5);
    // 构造不崩溃即可
}

TEST_CASE("OOKalmanFilter 恒定信号", "[ofilter]") {
    ocean::OOKalmanFilter<double> f(0.01, 0.3, 5);
    f.fill(5.0);
    for (int i = 0; i < 20; ++i)
        f.push(5.0);
    auto y = f.get();
    REQUIRE(std::isfinite(y));
}

TEST_CASE("OOKalmanFilter set 重新配置", "[ofilter]") {
    ocean::OOKalmanFilter<double> f(0.1, 0.5, 10);
    f.set(0.05, 0.3, 8);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}

TEST_CASE("OOKalmanFilter fill", "[ofilter]") {
    ocean::OOKalmanFilter<double> f(0.1, 0.3, 5);
    f.fill(0.0);
    f.push(1.0);
    REQUIRE(std::isfinite(f.get()));
}
