#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <dsp.hpp>

using Catch::Matchers::WithinAbs;

// ==================== DFT ====================

TEST_CASE("dft 正向变换 直流信号", "[dft]") {
    // 全1序列的DFT: 只有第0个分量非零, 值为N
    ocean::dft<double> d;
    d.set(4, false);
    ocean::complex<double> xn[4] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}};
    d.transform(xn);
    REQUIRE_THAT(xn[0].Re, WithinAbs(4.0, 1e-9));
    REQUIRE_THAT(xn[0].Im, WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[1].Re, WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[2].Re, WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[3].Re, WithinAbs(0.0, 1e-9));
}

TEST_CASE("dft 逆向变换", "[dft]") {
    // 先做正向DFT，再做逆向DFT，应该恢复原始信号
    ocean::dft<double> fwd, inv;
    fwd.set(4, false);
    inv.set(4, true);

    ocean::complex<double> xn[4] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}};
    ocean::complex<double> xk[4];
    // 正向
    for (int i = 0; i < 4; ++i) xk[i] = xn[i];
    fwd.transform(xk);
    // 逆向
    inv.transform(xk);
    // 验证恢复
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].Re, WithinAbs(xn[i].Re, 1e-9));
        REQUIRE_THAT(xk[i].Im, WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("dft 分离输出", "[dft]") {
    ocean::dft<double> d;
    d.set(4, false);
    ocean::complex<double> xn[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    ocean::complex<double> xk[4];
    d.transform(xn, xk);
    // 脉冲的DFT应全为1
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].Re, WithinAbs(1.0, 1e-9));
        REQUIRE_THAT(xk[i].Im, WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("dft clear", "[dft]") {
    ocean::dft<double> d;
    d.set(4);
    d.clear();
    // 不崩溃即可
}

// ==================== RDFT ====================

TEST_CASE("rdft 正向变换 实数信号", "[rdft]") {
    ocean::rdft<double> d;
    d.set(4);
    double xn[4] = {1, 1, 1, 1};
    ocean::complex<double> xk[4];
    d.transform(xn, xk);
    // 第0个分量 = 4 (直流)
    REQUIRE_THAT(xk[0].Re, WithinAbs(4.0, 1e-9));
    REQUIRE_THAT(xk[0].Im, WithinAbs(0.0, 1e-9));
}

// ==================== FFT ====================

TEST_CASE("fft 正向变换 2的幂", "[fft]") {
    ocean::fft<double> f;
    f.set(4, false);
    ocean::complex<double> xn[4] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}};
    f.transform(xn);
    REQUIRE_THAT(xn[0].Re, WithinAbs(4.0, 1e-9));
    REQUIRE_THAT(xn[1].Re, WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[2].Re, WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[3].Re, WithinAbs(0.0, 1e-9));
}

TEST_CASE("fft 逆向变换 2的幂", "[fft]") {
    ocean::fft<double> fwd, inv;
    fwd.set(8, false);
    inv.set(8, true);

    ocean::complex<double> xn[8] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}};
    ocean::complex<double> saved[8];
    for (int i = 0; i < 8; ++i) saved[i] = xn[i];

    fwd.transform(xn);
    inv.transform(xn);

    for (int i = 0; i < 8; ++i) {
        REQUIRE_THAT(xn[i].Re, WithinAbs(saved[i].Re, 1e-9));
        REQUIRE_THAT(xn[i].Im, WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("fft 非2的幂回退到DFT", "[fft]") {
    ocean::fft<double> f;
    f.set(3, false);
    ocean::complex<double> xn[3] = {{1, 0}, {2, 0}, {3, 0}};
    f.transform(xn);
    // 手动DFT验证: X[0] = 1+2+3 = 6
    REQUIRE_THAT(xn[0].Re, WithinAbs(6.0, 1e-9));
}

TEST_CASE("fft 分离输出", "[fft]") {
    ocean::fft<double> f;
    f.set(4, false);
    ocean::complex<double> xn[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    ocean::complex<double> xk[4];
    f.transform(xn, xk);
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].Re, WithinAbs(1.0, 1e-9));
        REQUIRE_THAT(xk[i].Im, WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("fft clear", "[fft]") {
    ocean::fft<double> f;
    f.set(8);
    f.clear();
}

// ==================== RFFT ====================

TEST_CASE("rfft 正向变换 2的幂", "[rfft]") {
    ocean::rfft<double> f;
    f.set(4);
    double xn[4] = {1, 1, 1, 1};
    ocean::complex<double> xk[4];
    f.transform(xn, xk);
    REQUIRE_THAT(xk[0].Re, WithinAbs(4.0, 1e-8));
}

TEST_CASE("rfft 正弦信号", "[rfft]") {
    // x[n] = sin(2*pi*n/8), n=0..7 => 频率1分量
    ocean::rfft<double> f;
    f.set(8);
    double xn[8];
    for (int i = 0; i < 8; ++i)
        xn[i] = std::sin(2.0 * 3.14159265358979323846 * i / 8);
    ocean::complex<double> xk[8];
    f.transform(xn, xk);
    // X[0] (直流) 应约0
    REQUIRE_THAT(xk[0].Re, WithinAbs(0.0, 1e-8));
    // |X[1]| 应该是4 (单频正弦)
    auto mag1 = std::sqrt(xk[1].Re * xk[1].Re + xk[1].Im * xk[1].Im);
    REQUIRE_THAT(mag1, WithinAbs(4.0, 1e-8));
}

// ==================== 循环卷积 ====================

TEST_CASE("circular_conv 2的幂 快速卷积", "[circular_conv]") {
    ocean::circular_conv<double> cc;
    cc.set(4);
    ocean::complex<double> xn1[4] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}};
    ocean::complex<double> xn2[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    ocean::complex<double> yn[4];
    cc.conv(xn1, xn2, yn);
    // 和脉冲卷积应等于自身
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(yn[i].Re, WithinAbs(xn1[i].Re, 1e-9));
    }
}

TEST_CASE("circular_conv 非2的幂 暴力卷积", "[circular_conv]") {
    ocean::circular_conv<double> cc;
    cc.set(3);
    ocean::complex<double> xn1[3] = {{1, 0}, {2, 0}, {3, 0}};
    ocean::complex<double> xn2[3] = {{1, 0}, {0, 0}, {0, 0}};
    ocean::complex<double> yn[3];
    cc.conv(xn1, xn2, yn);
    for (int i = 0; i < 3; ++i) {
        REQUIRE_THAT(yn[i].Re, WithinAbs(xn1[i].Re, 1e-9));
    }
}

TEST_CASE("circular_conv clear", "[circular_conv]") {
    ocean::circular_conv<double> cc;
    cc.set(4);
    cc.clear();
}

// ==================== ODigitalFilter 基类行为 ====================

TEST_CASE("ODigitalFilter 通过 OConvFilter 测试基类", "[dsp]") {
    // 创建一个简单的 FIR 滤波器: y = x (通过滤波器)
    // 注意: order 至少为 1，否则 Y 窗口长度为 0 会导致除零
    ocean::OConvFilter<double> f(3, 1, ocean::OFilterType_LowPass, 0.0);
    f.seta({0});           // 无反馈
    f.setb({1, 0, 0});    // 只保留最新输入
    f.fill(0.0);
    f.push(5.0);
    auto y = f.get();
    REQUIRE_THAT(y, WithinAbs(5.0, 1e-9));
}

TEST_CASE("OConvFilter 构造和基本操作", "[dsp]") {
    ocean::OConvFilter<double> f(3, 2, ocean::OFilterType_LowPass, 0.0);
    REQUIRE(f.length() == 3);
    REQUIRE(f.order() == 2);
    REQUIRE(f.type() == ocean::OFilterType_LowPass);
}

TEST_CASE("OConvFilter seta/setb 初始化列表", "[dsp]") {
    ocean::OConvFilter<double> f(3, 2, ocean::OFilterType_LowPass, 0.0);
    f.seta({1.0, 2.0});
    f.setb({0.5, 0.3, 0.2});
    // 不崩溃，系数已设置
    f.fill(0.0);
    f.push(1.0);
    REQUIRE_NOTHROW(f.get());
}

TEST_CASE("OConvFilter resize", "[dsp]") {
    ocean::OConvFilter<double> f(3, 2, ocean::OFilterType_LowPass, 0.0);
    f.resize(5, 3);
    REQUIRE(f.length() == 5);
    REQUIRE(f.order() == 3);
}

TEST_CASE("OConvFilter fill", "[dsp]") {
    ocean::OConvFilter<double> f(3, 1, ocean::OFilterType_LowPass, 0.0);
    f.seta({0});
    f.setb({1, 0, 0});
    f.fill(0.0);
    f.push(10.0);
    // B=[1,0,0], X=[0,0,10], 输出 = 1*10 + 0*0 + 0*0 = 10
    REQUIRE_THAT(f.get(), WithinAbs(10.0, 1e-9));
}
