/**
******************************************************************************
* @file    OCross.hpp
* @brief   曲线交点
* @author  透小犹
* @date    2024-1-22
* @attentionF
* 本文件已弃用, 请使用discrete_curve.hpp
******************************************************************************
* @interface
******************************************************************************
*/

#ifndef OCROSS_HPP
#define OCROSS_HPP

#include <vector>
#include <memory>

namespace ocean {

    struct OPoint {
        double x;
        double y;

        OPoint() = default;

        OPoint(double x, double y) : x(x), y(y) {}
    };

    OPoint cross(const std::vector<OPoint> &curve1, const std::vector<OPoint> &curve2) {
        auto check =
                [](OPoint p1, OPoint p2, OPoint p3, OPoint p4) {
                    auto k1 = (p2.y - p1.y) / (p2.x - p1.x);
                    auto b1 = p1.y - k1 * p1.x;
                    auto k2 = (p4.y - p3.y) / (p4.x - p3.x);
                    auto b2 = p3.y - k2 * p3.x;
                    if (k1 == k2)
                        return false;
                    auto x = (b2 - b1) / (k1 - k2);
                    auto y = k1 * x + b1;
                    return (p1.x <= x && x <= p2.x && p1.y <= y && y <= p2.y)
                           && (p3.x <= x && x <= p4.x && p3.y <= y && y <= p4.y);
                };

        auto y2min = std::min(curve2[0].y, curve2.back().y);
        auto y2max = std::max(curve2[0].y, curve2.back().y);
        size_t l1 = 0, r1 = curve1.size() - 1;
        while (l1 < r1 && (curve1[l1].y < y2min || curve1[l1].y > y2max))
            ++l1;
        while (l1 < r1 && (curve1[r1].y < y2min || curve1[r1].y > y2max))
            --r1;
        if (l1 == r1)
            return curve1[l1];

        size_t i = l1, j = 0, pi = r1, pj = curve2.size() - 1;
        while (!check(curve1[i], curve1[i + 1], curve2[j], curve2[j + 1])) {
            if (i == pi && j == pj)
                break;
            pi = i;
            pj = j;
            auto ymax = std::max(curve1[i].y, curve1[i + 1].y);
            auto ymin = std::min(curve1[i].y, curve1[i + 1].y);
            while (j < curve2.size() - 1 && curve2[j + 1].y < ymin)
                ++j;
            while (j && curve2[j].y > ymax)
                --j;
            auto xmax = std::max(curve2[j].x, curve2[j + 1].x);
            auto xmin = std::min(curve2[j].x, curve2[j + 1].x);
            while (i < curve1.size() - 1 && curve1[i + 1].x < xmin)
                ++i;
            while (i && curve1[i].x > xmax)
                --i;
        }
        auto k1 = (curve1[i + 1].y - curve1[i].y) / (curve1[i + 1].x - curve1[i].x);
        auto b1 = curve1[i].y - k1 * curve1[i].x;
        auto k2 = (curve2[j + 1].y - curve2[j].y) / (curve2[j + 1].x - curve2[j].x);
        auto b2 = curve2[j].y - k2 * curve2[j].x;
        auto x = (b2 - b1) / (k1 - k2);
        auto y = k1 * x + b1;
        return {x, y};
    }

}// namespace ocean

#endif// OCROSS_HPP
