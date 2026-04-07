#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <ring_buffer.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("RingBuffer default constructor", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w;
    REQUIRE(w.empty());
    REQUIRE(w.size() == 0);
    REQUIRE(w.capacity() == 0);
}

TEST_CASE("RingBuffer sized constructor", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    REQUIRE(w.empty());
    REQUIRE(w.size() == 0);
    REQUIRE(w.capacity() == 5);
}

TEST_CASE("RingBuffer push_back not full", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(10);
    w.push_back(20);
    w.push_back(30);
    REQUIRE(w.size() == 3);
    REQUIRE(w.front() == 10);
    REQUIRE(w.back() == 30);
    REQUIRE(w[1] == 20);
}

TEST_CASE("RingBuffer push_back overflow (cyclic)", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(3);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    // Window full: [1, 2, 3]
    REQUIRE(w.size() == 3);
    w.push_back(4);
    // Cyclic overwrite: logically [2, 3, 4]
    REQUIRE(w.size() == 3);
    REQUIRE(w[0] == 2);
    REQUIRE(w[1] == 3);
    REQUIRE(w[2] == 4);
    REQUIRE(w.front() == 2);
    REQUIRE(w.back() == 4);
}

TEST_CASE("RingBuffer push_front", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    // [1, 2, 3]
    w.push_front(0);
    // [0, 1, 2, 3]
    REQUIRE(w.size() == 4);
    REQUIRE(w[0] == 0);
    REQUIRE(w[3] == 3);
}

TEST_CASE("RingBuffer pop_back", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    w.pop_back();
    REQUIRE(w.size() == 2);
    REQUIRE(w.back() == 2);
}

TEST_CASE("RingBuffer pop_front", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    w.pop_front();
    REQUIRE(w.size() == 2);
    REQUIRE(w.front() == 2);
}

TEST_CASE("RingBuffer pop_back on empty", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(3);
    REQUIRE_NOTHROW(w.pop_back());
    REQUIRE(w.size() == 0);
}

TEST_CASE("RingBuffer pop_front on empty", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(3);
    REQUIRE_NOTHROW(w.pop_front());
    REQUIRE(w.size() == 0);
}

TEST_CASE("RingBuffer clear", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.clear();
    REQUIRE(w.empty());
    REQUIRE(w.size() == 0);
    REQUIRE(w.capacity() == 5); // capacity unchanged
}

TEST_CASE("RingBuffer resize", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(1);
    w.resize(10);
    REQUIRE(w.size() == 0);
    REQUIRE(w.capacity() == 10);
}

TEST_CASE("RingBuffer resize same size", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(1);
    w.resize(5);
    REQUIRE(w.size() == 1);
    REQUIRE(w.capacity() == 5);
}

TEST_CASE("RingBuffer fill", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(4);
    w.fill(7);
    REQUIRE(w.size() == 4);
    for (std::size_t i = 0; i < 4; ++i)
        REQUIRE(w[i] == 7);
}

TEST_CASE("RingBuffer move constructor", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(10);
    w.push_back(20);
    auto w2(std::move(w));
    REQUIRE(w2.size() == 2);
    REQUIRE(w2[0] == 10);
    REQUIRE(w2[1] == 20);
    REQUIRE(w.empty());
}

TEST_CASE("RingBuffer move assignment", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(10);
    oscilla::math::RingBuffer<int> w2(3);
    w2 = std::move(w);
    REQUIRE(w2.size() == 1);
    REQUIRE(w2[0] == 10);
    REQUIRE(w.empty());
}

TEST_CASE("RingBuffer data pointer", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(5);
    w.push_back(42);
    REQUIRE(w.data() != nullptr);
}

TEST_CASE("RingBuffer cyclic overwrite (push 10 into size 3)", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(3);
    for (int i = 1; i <= 10; ++i)
        w.push_back(i);
    // Should only retain last 3: 8, 9, 10
    REQUIRE(w.size() == 3);
    REQUIRE(w[0] == 8);
    REQUIRE(w[1] == 9);
    REQUIRE(w[2] == 10);
}

TEST_CASE("RingBuffer operator<<(scalar)", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w(3);
    w << 1;
    w << 2;
    REQUIRE(w.size() == 2);
    REQUIRE(w[0] == 1);
    REQUIRE(w[1] == 2);
}

TEST_CASE("RingBuffer operator<< and >> (window transfer)", "[ring_buffer]") {
    oscilla::math::RingBuffer<int> w1(5), w2(5);
    w1.push_back(10);
    w1.push_back(20);
    w2.push_back(0);
    // w1 << w2: w2.front() pushed to w1, w2.pop_front()
    w1 << w2;
    REQUIRE(w1.size() == 3);
    REQUIRE(w1.back() == 0);
    REQUIRE(w2.size() == 0);
}

TEST_CASE("RingBuffer double type", "[ring_buffer]") {
    oscilla::math::RingBuffer<double> w(3);
    w.push_back(1.5);
    w.push_back(2.5);
    REQUIRE_THAT(w[0], WithinAbs(1.5, 1e-12));
    REQUIRE_THAT(w[1], WithinAbs(2.5, 1e-12));
}
