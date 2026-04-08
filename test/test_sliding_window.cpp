#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <sliding_window.hpp>

using Catch::Matchers::WithinAbs;

TEST_CASE("sliding_window 默认构造", "[sliding_window]") {
    ocean::sliding_window<int> w;
    REQUIRE(w.empty());
    REQUIRE(w.size() == 0);
    REQUIRE(w.length() == 0);
}

TEST_CASE("sliding_window 带大小构造", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    REQUIRE(w.empty());
    REQUIRE(w.size() == 0);
    REQUIRE(w.length() == 5);
}

TEST_CASE("sliding_window push_back 未满", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(10);
    w.push_back(20);
    w.push_back(30);
    REQUIRE(w.size() == 3);
    REQUIRE(w.front() == 10);
    REQUIRE(w.back() == 30);
    REQUIRE(w[1] == 20);
}

TEST_CASE("sliding_window push_back 满窗口覆盖", "[sliding_window]") {
    ocean::sliding_window<int> w(3);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    // 窗口满: [1, 2, 3]
    REQUIRE(w.size() == 3);
    w.push_back(4);
    // 窗口满, 覆盖最老元素: [4, 2, 3] -> front=4? 不对, 是循环的
    // 实际上: Offset变为1, Data[0]=4, 所以逻辑上 [2,3,4]
    REQUIRE(w.size() == 3);
    REQUIRE(w[0] == 2);
    REQUIRE(w[1] == 3);
    REQUIRE(w[2] == 4);
    REQUIRE(w.front() == 2);
    REQUIRE(w.back() == 4);
}

TEST_CASE("sliding_window push_front", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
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

TEST_CASE("sliding_window pop_back", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    w.pop_back();
    REQUIRE(w.size() == 2);
    REQUIRE(w.back() == 2);
}

TEST_CASE("sliding_window pop_front", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.push_back(3);
    w.pop_front();
    REQUIRE(w.size() == 2);
    REQUIRE(w.front() == 2);
}

TEST_CASE("sliding_window pop_back 空", "[sliding_window]") {
    ocean::sliding_window<int> w(3);
    REQUIRE_NOTHROW(w.pop_back());
    REQUIRE(w.size() == 0);
}

TEST_CASE("sliding_window pop_front 空", "[sliding_window]") {
    ocean::sliding_window<int> w(3);
    REQUIRE_NOTHROW(w.pop_front());
    REQUIRE(w.size() == 0);
}

TEST_CASE("sliding_window clear", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(1);
    w.push_back(2);
    w.clear();
    REQUIRE(w.empty());
    REQUIRE(w.size() == 0);
    REQUIRE(w.length() == 5); // 容量不变
}

TEST_CASE("sliding_window resize", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(1);
    w.resize(10);
    REQUIRE(w.size() == 0);
    REQUIRE(w.length() == 10);
}

TEST_CASE("sliding_window resize 相同大小", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(1);
    w.resize(5);
    REQUIRE(w.size() == 1);
    REQUIRE(w.length() == 5);
}

TEST_CASE("sliding_window fill", "[sliding_window]") {
    ocean::sliding_window<int> w(4);
    w.fill(7);
    REQUIRE(w.size() == 4);
    for (std::size_t i = 0; i < 4; ++i)
        REQUIRE(w[i] == 7);
}

TEST_CASE("sliding_window 移动构造", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(10);
    w.push_back(20);
    auto w2(std::move(w));
    REQUIRE(w2.size() == 2);
    REQUIRE(w2[0] == 10);
    REQUIRE(w2[1] == 20);
    REQUIRE(w.empty());
}

TEST_CASE("sliding_window 移动赋值", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(10);
    ocean::sliding_window<int> w2(3);
    w2 = std::move(w);
    REQUIRE(w2.size() == 1);
    REQUIRE(w2[0] == 10);
    REQUIRE(w.empty());
}

TEST_CASE("sliding_window data 指针", "[sliding_window]") {
    ocean::sliding_window<int> w(5);
    w.push_back(42);
    REQUIRE(w.data() != nullptr);
}

TEST_CASE("sliding_window 循环覆盖多次", "[sliding_window]") {
    ocean::sliding_window<int> w(3);
    for (int i = 1; i <= 10; ++i)
        w.push_back(i);
    // 最终应只保留最后3个: 8, 9, 10
    REQUIRE(w.size() == 3);
    REQUIRE(w[0] == 8);
    REQUIRE(w[1] == 9);
    REQUIRE(w[2] == 10);
}

TEST_CASE("sliding_window operator<< 标量", "[sliding_window]") {
    ocean::sliding_window<int> w(3);
    w << 1;
    w << 2;
    REQUIRE(w.size() == 2);
    REQUIRE(w[0] == 1);
    REQUIRE(w[1] == 2);
}

TEST_CASE("sliding_window operator<< 和 >> 窗口间传输", "[sliding_window]") {
    ocean::sliding_window<int> w1(5), w2(5);
    w1.push_back(10);
    w1.push_back(20);
    w2.push_back(0);
    // w1 << w2: w2.front()推到w1, w2.pop_front()
    w1 << w2;
    REQUIRE(w1.size() == 3);
    REQUIRE(w1.back() == 0);
    REQUIRE(w2.size() == 0);
}

TEST_CASE("sliding_window double 类型", "[sliding_window]") {
    ocean::sliding_window<double> w(3);
    w.push_back(1.5);
    w.push_back(2.5);
    REQUIRE_THAT(w[0], WithinAbs(1.5, 1e-12));
    REQUIRE_THAT(w[1], WithinAbs(2.5, 1e-12));
}
