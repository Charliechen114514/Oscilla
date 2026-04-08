/**
******************************************************************************
* @file    discrete_curve.hpp
* @brief   离散曲线
* @author  透小犹
* @date    2024-3-2
******************************************************************************
* @interface
******************************************************************************
*/

#ifndef DISCRETE_CURVE_HPP
#define DISCRETE_CURVE_HPP

#include <vector>
#include <memory>
#include <initializer_list>

namespace ocean {

    template<class T = double>
    class discrete_curve {
    public:
        using point_t = std::pair<T, T>;
        using curve_t = std::vector<point_t>;

        discrete_curve() = default;

        explicit discrete_curve(curve_t const &data) : data(data) {
            // TODO 移除重复点
        }

        discrete_curve(std::initializer_list<std::initializer_list<T>> const &data) {
            for (auto const &p: data)
                this->data.emplace_back(*p.begin(), *(p.begin() + 1));
        }

        // 求交点
        std::unique_ptr<point_t> cross(discrete_curve const &other, T err = 1e-6) const {
            // TODO 特判: any curve.size() < 2
            // 退出条件: 两线段求交点
            if (data.size() == 2 && other.data.size() == 2) {
                auto x1 = data[0].first, y1 = data[0].second, x2 = data[1].first, y2 = data[1].second;
                auto x3 = other.data[0].first, y3 = other.data[0].second, x4 = other.data[1].first, y4 = other.data[1].second;
                auto k1 = (y2 - y1) / (x2 - x1);
                auto k2 = (y4 - y3) / (x4 - x3);
                auto b1 = y1 - k1 * x1;
                auto b2 = y3 - k2 * x3;
                if (k1 == k2) return nullptr;
                // TODO 特判: 两线段平行
                auto x = (b2 - b1) / (k1 - k2);
                auto y = k1 * x + b1;
                if (x1 > x2) std::swap(x1, x2);
                if (y1 > y2) std::swap(y1, y2);
                if (x1 - err <= x && x <= x2 + err && y1 - err <= y && y <= y2 + err)
                    return std::make_unique<point_t>(x, y);
                return nullptr;
            }
            // 采用AABB模型(Aixe Align Bounding Box)构建每条曲线的包围盒
            // 对构建好的包围盒进行干涉判断, 若空间干涉, 进行下一步, 否则退出本次判断
            auto box1 = boundingBox();
            auto box2 = other.boundingBox();
            if (!isIntersect(box1, box2))// 干涉判断
                return nullptr;
            // 对干涉空间内的曲线进行二分, 即分成2段
            // 2条曲线则分成4段, 两两进行检测
            std::vector<discrete_curve> subCurves1, subCurves2;
            if (data.size() == 2 || data.size() <= other.data.size() / 2)
                subCurves1.emplace_back(data);
            else {
                auto mid = data.size() / 2;
                subCurves1.emplace_back(std::vector<point_t>(data.begin(), data.begin() + mid + 1));
                subCurves1.emplace_back(std::vector<point_t>(data.begin() + mid, data.end()));
            }
            if (other.data.size() == 2 || other.data.size() <= data.size() / 2)
                subCurves2.emplace_back(other.data);
            else {
                auto mid = other.data.size() / 2;
                subCurves2.emplace_back(std::vector<point_t>(other.data.begin(), other.data.begin() + mid + 1));
                subCurves2.emplace_back(std::vector<point_t>(other.data.begin() + mid, other.data.end()));
            }
            for (auto const &curve1: subCurves1)
                for (auto const &curve2: subCurves2) {
                    auto p = curve1.cross(curve2);
                    if (p) return p;
                }
            return nullptr;
        }

    private:
        curve_t data;

        // 包围盒数据结构
        struct BoundingBoxTypeDef {
            T xmin;
            T xmax;
            T ymin;
            T ymax;
        };

        // 构建包围盒
        BoundingBoxTypeDef boundingBox() const {
            BoundingBoxTypeDef box = {data[0].first, data[0].first, data[0].second, data[0].second};
            for (auto const &p: data) {
                if (p.first < box.xmin) box.xmin = p.first;
                if (p.first > box.xmax) box.xmax = p.first;
                if (p.second < box.ymin) box.ymin = p.second;
                if (p.second > box.ymax) box.ymax = p.second;
            }
            return box;
        }

        // 干涉判断
        static bool isIntersect(BoundingBoxTypeDef const &box1, BoundingBoxTypeDef const &box2) {
            // (x1,y1)(x2,y2)为box1左下和右上角的两个点
            // (x3,y3)(x4,y4)为box2左下和右上角的两个点
            auto x1 = box1.xmin, y1 = box1.ymin, x2 = box1.xmax, y2 = box1.ymax;
            auto x3 = box2.xmin, y3 = box2.ymin, x4 = box2.xmax, y4 = box2.ymax;
            return std::max(x1, x3) <= std::min(x2, x4) && std::max(y1, y3) <= std::min(y2, y4);
        }
    };

}// namespace ocean

#endif// DISCRETE_CURVE_HPP
