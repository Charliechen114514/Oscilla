#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <complex.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("complex 默认构造", "[complex]") {
    ocean::complex<double> z;
    REQUIRE_THAT(z.Re, WithinAbs(0.0, 1e-12));
    REQUIRE_THAT(z.Im, WithinAbs(0.0, 1e-12));
}

TEST_CASE("complex 带参构造", "[complex]") {
    ocean::complex<double> z(3.0, 4.0);
    REQUIRE_THAT(z.Re, WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(z.Im, WithinAbs(4.0, 1e-12));
}

TEST_CASE("complex 带参构造只给实部", "[complex]") {
    ocean::complex<double> z(5.0);
    REQUIRE_THAT(z.Re, WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(z.Im, WithinAbs(0.0, 1e-12));
}

TEST_CASE("complex 加法 complex+complex", "[complex]") {
    ocean::complex<double> a(1.0, 2.0), b(3.0, 4.0);
    auto c = a + b;
    REQUIRE_THAT(c.Re, WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(6.0, 1e-12));
}

TEST_CASE("complex 减法 complex-complex", "[complex]") {
    ocean::complex<double> a(5.0, 7.0), b(2.0, 3.0);
    auto c = a - b;
    REQUIRE_THAT(c.Re, WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(4.0, 1e-12));
}

TEST_CASE("complex 乘法 complex*complex", "[complex]") {
    // (1+2i)*(3+4i) = 3+4i+6i+8i^2 = 3-8+10i = -5+10i
    ocean::complex<double> a(1.0, 2.0), b(3.0, 4.0);
    auto c = a * b;
    REQUIRE_THAT(c.Re, WithinAbs(-5.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(10.0, 1e-12));
}

TEST_CASE("complex 除法 complex/complex", "[complex]") {
    // (1+2i)/(3+4i) = (1+2i)(3-4i)/(9+16) = (3+8+6i-4i)/25 = (11+2i)/25
    ocean::complex<double> a(1.0, 2.0), b(3.0, 4.0);
    auto c = a / b;
    REQUIRE_THAT(c.Re, WithinAbs(11.0 / 25.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(2.0 / 25.0, 1e-12));
}

TEST_CASE("complex 复合赋值 +=  - complex", "[complex]") {
    ocean::complex<double> a(1.0, 2.0);
    a += ocean::complex<double>(3.0, 4.0);
    REQUIRE_THAT(a.Re, WithinAbs(4.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(6.0, 1e-12));
}

TEST_CASE("complex 复合赋值 -=  - complex", "[complex]") {
    ocean::complex<double> a(5.0, 7.0);
    a -= ocean::complex<double>(2.0, 3.0);
    REQUIRE_THAT(a.Re, WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(4.0, 1e-12));
}

TEST_CASE("complex 复合赋值 *=  - complex", "[complex]") {
    ocean::complex<double> a(1.0, 2.0);
    a *= ocean::complex<double>(3.0, 4.0);
    REQUIRE_THAT(a.Re, WithinAbs(-5.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(10.0, 1e-12));
}

TEST_CASE("complex 复合赋值 /=  - complex", "[complex]") {
    ocean::complex<double> a(1.0, 2.0);
    a /= ocean::complex<double>(3.0, 4.0);
    REQUIRE_THAT(a.Re, WithinAbs(11.0 / 25.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(2.0 / 25.0, 1e-12));
}

TEST_CASE("complex 标量加法 complex+T", "[complex]") {
    ocean::complex<double> a(1.0, 2.0);
    auto c = a + 5.0;
    REQUIRE_THAT(c.Re, WithinAbs(6.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(2.0, 1e-12));
}

TEST_CASE("complex 标量减法 complex-T", "[complex]") {
    ocean::complex<double> a(5.0, 3.0);
    auto c = a - 2.0;
    REQUIRE_THAT(c.Re, WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(3.0, 1e-12));
}

TEST_CASE("complex 标量乘法 complex*T", "[complex]") {
    ocean::complex<double> a(2.0, 3.0);
    auto c = a * 4.0;
    REQUIRE_THAT(c.Re, WithinAbs(8.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(12.0, 1e-12));
}

TEST_CASE("complex 标量除法 complex/T", "[complex]") {
    ocean::complex<double> a(8.0, 12.0);
    auto c = a / 4.0;
    REQUIRE_THAT(c.Re, WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(3.0, 1e-12));
}

TEST_CASE("complex 复合赋值 += T", "[complex]") {
    ocean::complex<double> a(1.0, 2.0);
    a += 5.0;
    REQUIRE_THAT(a.Re, WithinAbs(6.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(2.0, 1e-12));
}

TEST_CASE("complex 复合赋值 -= T", "[complex]") {
    ocean::complex<double> a(5.0, 3.0);
    a -= 2.0;
    REQUIRE_THAT(a.Re, WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(3.0, 1e-12));
}

TEST_CASE("complex 复合赋值 *= T", "[complex]") {
    ocean::complex<double> a(2.0, 3.0);
    a *= 4.0;
    REQUIRE_THAT(a.Re, WithinAbs(8.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(12.0, 1e-12));
}

TEST_CASE("complex 复合赋值 /= T", "[complex]") {
    ocean::complex<double> a(8.0, 12.0);
    a /= 4.0;
    REQUIRE_THAT(a.Re, WithinAbs(2.0, 1e-12));
    REQUIRE_THAT(a.Im, WithinAbs(3.0, 1e-12));
}

TEST_CASE("complex 一元负号", "[complex]") {
    ocean::complex<double> a(3.0, -4.0);
    auto c = -a;
    REQUIRE_THAT(c.Re, WithinAbs(-3.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(4.0, 1e-12));
}

TEST_CASE("complex conj 共轭", "[complex]") {
    ocean::complex<double> a(3.0, 4.0);
    auto c = a.conj();
    REQUIRE_THAT(c.Re, WithinAbs(3.0, 1e-12));
    REQUIRE_THAT(c.Im, WithinAbs(-4.0, 1e-12));
}

TEST_CASE("make_complex 极坐标构造", "[complex]") {
    // A=2, Theta=PI/2 => (0, 2)
    auto z = ocean::make_complex<double>(2.0, 3.14159265358979323846 / 2.0);
    REQUIRE_THAT(z.Re, WithinAbs(0.0, 1e-12));
    REQUIRE_THAT(z.Im, WithinAbs(2.0, 1e-12));
}

TEST_CASE("make_complex 极坐标构造 零角度", "[complex]") {
    auto z = ocean::make_complex<double>(5.0, 0.0);
    REQUIRE_THAT(z.Re, WithinAbs(5.0, 1e-12));
    REQUIRE_THAT(z.Im, WithinAbs(0.0, 1e-12));
}

TEST_CASE("complex float 模板实例化", "[complex]") {
    ocean::complex<float> a(1.0f, 2.0f), b(3.0f, 4.0f);
    auto c = a + b;
    REQUIRE_THAT(c.Re, WithinAbs(4.0f, 1e-5f));
    REQUIRE_THAT(c.Im, WithinAbs(6.0f, 1e-5f));
}
