#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <dsp.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("std::complex<double> arithmetic matches expected results", "[complex_compat]") {
    // (1+2i)*(3+4i) = 3+4i+6i+8i^2 = -5+10i
    std::complex<double> a(1.0, 2.0), b(3.0, 4.0);
    auto c = a * b;
    REQUIRE_THAT(c.real(), WithinAbs(-5.0, 1e-12));
    REQUIRE_THAT(c.imag(), WithinAbs(10.0, 1e-12));
}

TEST_CASE("std::polar creates complex from magnitude and angle", "[complex_compat]") {
    // A=2, theta=pi/2 => (0, 2)
    auto z = std::polar(2.0, 3.14159265358979323846 / 2.0);
    REQUIRE_THAT(z.real(), WithinAbs(0.0, 1e-12));
    REQUIRE_THAT(z.imag(), WithinAbs(2.0, 1e-12));
}

TEST_CASE("std::polar zero angle", "[complex_compat]") {
    auto z = std::polar(5.0, 0.0);
    REQUIRE_THAT(z.real(), WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(z.imag(), WithinAbs(0.0, 1e-12));
}

TEST_CASE("std::conj produces conjugate", "[complex_compat]") {
    std::complex<double> a(3.0, 4.0);
    auto c = std::conj(a);
    REQUIRE_THAT(c.real(), WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c.imag(), WithinAbs(-4.0, 1e-12));
}

TEST_CASE("std::complex works with DFT forward and inverse", "[complex_compat]") {
    // Verify std::complex<double> integrates correctly with the DFT class
    oscilla::math::DFT<double> fwd, inv;
    fwd.set(4, false);
    inv.set(4, true);

    std::complex<double> xn[4] = {{2, 0}, {3, 0}, {4, 0}, {5, 0}};
    std::complex<double> xk[4];
    for (int i = 0; i < 4; ++i) xk[i] = xn[i];

    fwd.transform(xk);
    inv.transform(xk);

    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].real(), WithinAbs(xn[i].real(), 1e-9));
        REQUIRE_THAT(xk[i].imag(), WithinAbs(0.0, 1e-9));
    }
}

TEST_CASE("std::complex works with FFT", "[complex_compat]") {
    // Verify std::complex<double> integrates correctly with the FFT class
    oscilla::math::FFT<double> f;
    f.set(4, false);
    std::complex<double> xn[4] = {{1, 0}, {0, 0}, {0, 0}, {0, 0}};
    std::complex<double> xk[4];
    f.transform(xn, xk);
    // Impulse FFT should be all ones
    for (int i = 0; i < 4; ++i) {
        REQUIRE_THAT(xk[i].real(), WithinAbs(1.0, 1e-9));
        REQUIRE_THAT(xk[i].imag(), WithinAbs(0.0, 1e-9));
    }
}
