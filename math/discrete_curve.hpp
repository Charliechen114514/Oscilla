/**
 * @file    discrete_curve.hpp
 * @brief   离散曲线及其交点计算
 * @author  Oscilla
 * @date    2026-04-07
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <utility>
#include <vector>

namespace oscilla::math {

/**
 * @brief 离散曲线，由一组二维点构成。支持求两条曲线的交点。
 *
 * @tparam T 坐标值类型，默认 double
 */
template <class T = double>
class DiscreteCurve {
public:
    using point_t = std::pair<T, T>;
    using curve_t = std::vector<point_t>;

    DiscreteCurve() = default;

    explicit DiscreteCurve(const curve_t& data) : data_(data) {}

    DiscreteCurve(std::initializer_list<std::initializer_list<T>> const& data) {
        for (auto const& p : data)
            data_.emplace_back(*p.begin(), *(p.begin() + 1));
    }

    /**
     * @brief 查找两条曲线的交点。
     *
     * @param other 另一条曲线
     * @param err   坐标误差容限
     * @return 交点（如果存在），否则 std::nullopt
     */
    std::optional<point_t> cross(const DiscreteCurve& other, T err = T(1e-6)) const {
        // 两段线段快速路径
        if (data_.size() == 2 && other.data_.size() == 2) {
            auto [x1, y1] = data_[0];
            auto [x2, y2] = data_[1];
            auto [x3, y3] = other.data_[0];
            auto [x4, y4] = other.data_[1];
            auto k1 = (y2 - y1) / (x2 - x1);
            auto k2 = (y4 - y3) / (x4 - x3);
            auto b1 = y1 - k1 * x1;
            auto b2 = y3 - k2 * x3;
            if (k1 == k2) return std::nullopt;
            auto x = (b2 - b1) / (k1 - k2);
            auto y = k1 * x + b1;
            auto [lx1, lx2] = std::minmax(x1, x2);
            auto [ly1, ly2] = std::minmax(y1, y2);
            if (lx1 - err <= x && x <= lx2 + err && ly1 - err <= y && y <= ly2 + err)
                return point_t{x, y};
            return std::nullopt;
        }

        // AABB 快速排斥
        auto box1 = bounding_box();
        auto box2 = other.bounding_box();
        if (!is_intersect(box1, box2)) return std::nullopt;

        // 分治
        std::vector<DiscreteCurve> sub1, sub2;
        if (data_.size() == 2 || data_.size() <= other.data_.size() / 2) {
            sub1.emplace_back(data_);
        } else {
            auto mid = data_.size() / 2;
            sub1.emplace_back(curve_t(data_.begin(), data_.begin() + mid + 1));
            sub1.emplace_back(curve_t(data_.begin() + mid, data_.end()));
        }
        if (other.data_.size() == 2 || other.data_.size() <= data_.size() / 2) {
            sub2.emplace_back(other.data_);
        } else {
            auto mid = other.data_.size() / 2;
            sub2.emplace_back(curve_t(other.data_.begin(), other.data_.begin() + mid + 1));
            sub2.emplace_back(curve_t(other.data_.begin() + mid, other.data_.end()));
        }
        for (auto const& c1 : sub1)
            for (auto const& c2 : sub2) {
                auto p = c1.cross(c2);
                if (p) return p;
            }
        return std::nullopt;
    }

private:
    curve_t data_;

    struct BoundingBox {
        T xmin, xmax, ymin, ymax;
    };

    BoundingBox bounding_box() const {
        BoundingBox box{data_[0].first, data_[0].first, data_[0].second, data_[0].second};
        for (auto const& p : data_) {
            if (p.first < box.xmin) box.xmin = p.first;
            if (p.first > box.xmax) box.xmax = p.first;
            if (p.second < box.ymin) box.ymin = p.second;
            if (p.second > box.ymax) box.ymax = p.second;
        }
        return box;
    }

    static bool is_intersect(const BoundingBox& a, const BoundingBox& b) {
        return std::max(a.xmin, b.xmin) <= std::min(a.xmax, b.xmax)
            && std::max(a.ymin, b.ymin) <= std::min(a.ymax, b.ymax);
    }
};

} // namespace oscilla::math
