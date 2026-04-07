#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <dsp.hpp>

using Catch::Matchers::WithinAbs;

// ==================== DFT ====================

TEST_CASE("DFT forward transform DC signal", "[dft]") {
    // All-ones sequence DFT: only bin 0 is nonzero, value = N
    oscilla::math::DFT<double> d;
    d.set(4, false);
    std::complex<double> xn[4] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}};
    d.transform(xn);
    REQUIRE_THAT(xn[0].real(), WithinAbs(4.0, 1e-9));
    REQUIRE_THAT(xn[0].imag(), WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[1].real(), WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[2].real(), WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[3].real(), WithinAbs(0.0, 1e-9));
}

TEST_CASE("DFT inverse transform", "[dft]") {
    // Forward DFT then inverse DFT should recover the original signal
    oscilla::math::DFT<double> fwd, inv;
    fwd.set(4, false);
    inv.set(4, true);

    std::complex<double> xn[4] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}};
    std::complex<double> xk[4];
    // Forward
    for (int i = 0; i < 4; ++i) xk[i] = xn[i];
    fwd.transform(xk);
    // Inverse
    inv.transform(xk);
    // Verify recovery
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].real(), WithinAbs(xn[i].real(), 1e-9));
        REQUIRE_THAT(xk[i].imag(), WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("DFT separate output", "[dft]") {
    oscilla::math::DFT<double> d;
    d.set(4, false);
    std::complex<double> xn[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    std::complex<double> xk[4];
    d.transform(xn, xk);
    // Impulse DFT should be all ones
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].real(), WithinAbs(1.0, 1e-9));
        REQUIRE_THAT(xk[i].imag(), WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("DFT clear", "[dft]") {
    oscilla::math::DFT<double> d;
    d.set(4);
    d.clear();
    // Should not crash
}

// ==================== RDFT ====================

TEST_CASE("RDFT forward transform real signal", "[rdft]") {
    oscilla::math::RDFT<double> d;
    d.set(4);
    double xn[4] = {1, 1, 1, 1};
    std::complex<double> xk[4];
    d.transform(xn, xk);
    // Bin 0 = 4 (DC)
    REQUIRE_THAT(xk[0].real(), WithinAbs(4.0, 1e-9));
    REQUIRE_THAT(xk[0].imag(), WithinAbs(0.0, 1e-9));
}

// ==================== FFT ====================

TEST_CASE("FFT forward transform power-of-2", "[fft]") {
    oscilla::math::FFT<double> f;
    f.set(4, false);
    std::complex<double> xn[4] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}};
    f.transform(xn);
    REQUIRE_THAT(xn[0].real(), WithinAbs(4.0, 1e-9));
    REQUIRE_THAT(xn[1].real(), WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[2].real(), WithinAbs(0.0, 1e-9));
    REQUIRE_THAT(xn[3].real(), WithinAbs(0.0, 1e-9));
}

TEST_CASE("FFT inverse transform power-of-2", "[fft]") {
    oscilla::math::FFT<double> fwd, inv;
    fwd.set(8, false);
    inv.set(8, true);

    std::complex<double> xn[8] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}};
    std::complex<double> saved[8];
    for (int i = 0; i < 8; ++i) saved[i] = xn[i];

    fwd.transform(xn);
    inv.transform(xn);

    for (int i = 0; i < 8; ++i) {
        REQUIRE_THAT(xn[i].real(), WithinAbs(saved[i].real(), 1e-9));
        REQUIRE_THAT(xn[i].imag(), WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("FFT non-power-of-2 fallback to DFT", "[fft]") {
    oscilla::math::FFT<double> f;
    f.set(3, false);
    std::complex<double> xn[3] = {{1, 0}, {2, 0}, {3, 0}};
    f.transform(xn);
    // Manual DFT verification: X[0] = 1+2+3 = 6
    REQUIRE_THAT(xn[0].real(), WithinAbs(6.0, 1e-9));
}

TEST_CASE("FFT separate output", "[fft]") {
    oscilla::math::FFT<double> f;
    f.set(4, false);
    std::complex<double> xn[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    std::complex<double> xk[4];
    f.transform(xn, xk);
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].real(), WithinAbs(1.0, 1e-9));
        REQUIRE_THAT(xk[i].imag(), WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("FFT clear", "[fft]") {
    oscilla::math::FFT<double> f;
    f.set(8);
    f.clear();
}

// ==================== RFFT ====================

TEST_CASE("RFFT forward transform power-of-2", "[rfft]") {
    oscilla::math::RFFT<double> f;
    f.set(4);
    double xn[4] = {1, 1, 1, 1};
    std::complex<double> xk[4];
    f.transform(xn, xk);
    REQUIRE_THAT(xk[0].real(), WithinAbs(4.0, 1e-8));
}

TEST_CASE("RFFT sine signal", "[rfft]") {
    // x[n] = sin(2*pi*n/8), n=0..7 => frequency bin 1 component
    oscilla::math::RFFT<double> f;
    f.set(8);
    double xn[8];
    for (int i = 0; i < 8; ++i)
        xn[i] = std::sin(2.0 * 3.14159265358979323846 * i / 8);
    std::complex<double> xk[8];
    f.transform(xn, xk);
    // X[0] (DC) should be ~0
    REQUIRE_THAT(xk[0].real(), WithinAbs(0.0, 1e-8));
    // |X[1]| should be 4 (single-frequency sine)
    auto mag1 = std::sqrt(xk[1].real() * xk[1].real() + xk[1].imag() * xk[1].imag());
    REQUIRE_THAT(mag1, WithinAbs(4.0, 1e-8));
}

// ==================== Circular Convolution ====================

TEST_CASE("CircularConv power-of-2 fast convolution", "[circular_conv]") {
    oscilla::math::CircularConv<double> cc;
    cc.set(4);
    std::complex<double> xn1[4] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}};
    std::complex<double> xn2[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    std::complex<double> yn[4];
    cc.conv(xn1, xn2, yn);
    // Convolution with impulse should equal itself
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(yn[i].real(), WithinAbs(xn1[i].real(), 1e-9));
    }
}

TEST_CASE("CircularConv non-power-of-2 brute-force convolution", "[circular_conv]") {
    oscilla::math::CircularConv<double> cc;
    cc.set(3);
    std::complex<double> xn1[3] = {{1, 0}, {2, 0}, {3, 0}};
    std::complex<double> xn2[3] = {{1, 0}, {0, 0}, {0, 0}};
    std::complex<double> yn[3];
    cc.conv(xn1, xn2, yn);
    for (int i = 0; i < 3; ++i) {
        REQUIRE_THAT(yn[i].real(), WithinAbs(xn1[i].real(), 1e-9));
    }
}

TEST_CASE("CircularConv clear", "[circular_conv]") {
    oscilla::math::CircularConv<double> cc;
    cc.set(4);
    cc.clear();
}

// ==================== DigitalFilter base class behavior ====================

TEST_CASE("DigitalFilter through ConvFilter base class test", "[dsp]") {
    // Create a simple FIR filter: y = x (passthrough via filter)
    // Note: order must be at least 1, otherwise Y window length 0 causes divide-by-zero
    oscilla::math::ConvFilter<double> f(3, 1, oscilla::math::FilterType::LowPass, 0.0);
    f.set_a({0});           // no feedback
    f.set_b({1, 0, 0});    // keep only latest input
    f.fill(0.0);
    f.push(5.0);
    auto y = f.get();
    REQUIRE_THAT(y, WithinAbs(5.0, 1e-9));
}

TEST_CASE("ConvFilter constructor and basic access", "[dsp]") {
    oscilla::math::ConvFilter<double> f(3, 2, oscilla::math::FilterType::LowPass, 0.0);
    REQUIRE(f.length() == 3);
    REQUIRE(f.order() == 2);
    REQUIRE(f.type() == oscilla::math::FilterType::LowPass);
}

TEST_CASE("ConvFilter set_a/set_b initializer list", "[dsp]") {
    oscilla::math::ConvFilter<double> f(3, 2, oscilla::math::FilterType::LowPass, 0.0);
    f.set_a({1.0, 2.0});
    f.set_b({0.5, 0.3, 0.2});
    // Should not crash, coefficients set
    f.fill(0.0);
    f.push(1.0);
    REQUIRE_NOTHROW(f.get());
}

TEST_CASE("ConvFilter resize", "[dsp]") {
    oscilla::math::ConvFilter<double> f(3, 2, oscilla::math::FilterType::LowPass, 0.0);
    f.resize(5, 3);
    REQUIRE(f.length() == 5);
    REQUIRE(f.order() == 3);
}

TEST_CASE("ConvFilter fill", "[dsp]") {
    oscilla::math::ConvFilter<double> f(3, 1, oscilla::math::FilterType::LowPass, 0.0);
    f.set_a({0});
    f.set_b({1, 0, 0});
    f.fill(0.0);
    f.push(10.0);
    // B=[1,0,0], X=[0,0,10], output = 1*10 + 0*0 + 0*0 = 10
    REQUIRE_THAT(f.get(), WithinAbs(10.0, 1e-9));
}
