#ifndef OMATH_HPP
#define OMATH_HPP

#include <cmath>
#include <functional>
#include <limits>
#include <memory>

namespace ocean {

using oreal = long double;
constexpr oreal OREAL_MAX = std::numeric_limits<oreal>::max();
constexpr oreal OREAL_MIN = std::numeric_limits<oreal>::min();

constexpr oreal PI = 3.141592653589793238462643383279502884197169399375105820974944592307816406286;

namespace ORealField {

using func_type = std::function<oreal(oreal)>;

// ----------牛顿迭代法----------
inline oreal Newton_solve(const func_type &f, const func_type &f_, oreal x0 = 0, oreal y = 0, oreal eps = 1e-6) {
  auto y0 = f(x0);
  while (std::abs(y0 - y) > eps) {
	x0 -= y0 / f_(x0);
	y0 = f(x0);
  }
  return x0;
}
inline oreal Newton_solve(const func_type &f, oreal x0 = 0, oreal y = 0, oreal eps = 1e-6) {
  auto y0 = f(x0);
  while (std::abs(y0 - y) > eps) {
	x0 -= y0 * eps / (f(x0 + eps) - y0);
	y0 = f(x0);
  }
  return x0;
}

inline int poly_solve(const oreal *poly, oreal *roots, int n, oreal eps = 1e-6) {
  // 合法性检查
  if (!poly || !roots || n < 0)
	return -1;
  // 去除前导0
  int i, j;
  for (i = 0; i < n && poly[i] == 0; ++i)
	;
  if (i)
	return poly_solve(poly + i, roots, n - i, eps);
  // 递归终止
  if (n == 0)
	return poly[0] == 0 ? -1 : 0;
  if (n == 1) {
	auto k = poly[0];
	auto b = poly[1];
	if (k == 0)
	  return b == 0 ? -1 : 0;
	roots[0] = -b / k;
	return 1;
  }
  // 求导
  auto poly_d = std::make_unique<oreal[]>(n);
  for (i = 0; i < n; ++i)
	poly_d[i] = poly[i] * (n - i);
  // 求驻点
  auto roots_d = std::make_unique<oreal[]>(n - 1);
  auto n_d = poly_solve(poly_d.get(), roots_d.get(), n - 1);
  // 求根
  auto f = [&](oreal x) {
	if (x == OREAL_MAX)
	  return poly[0] > 0 ? OREAL_MAX : -OREAL_MAX;
	if (x == -OREAL_MAX) {
	  if (!(n & 1))
		x = OREAL_MAX;
	  return (poly[0] > 0) ^ (x > 0) ? -OREAL_MAX : OREAL_MAX;
	}
	oreal y = 0;
	for (int i = 0; i <= n; ++i)
	  y = y * x + poly[i];
	return y;
  };
  auto f_ = [&](oreal x) {
	if (x == OREAL_MAX)
	  return poly[0] > 0 ? OREAL_MAX : -OREAL_MAX;
	if (x == -OREAL_MAX) {
	  if (!(n & 1))
		x = OREAL_MAX;
	  return (poly[0] > 0) ^ (x > 0) ? -OREAL_MAX : OREAL_MAX;
	}
	oreal y = 0;
	for (int i = 0; i < n - 1; ++i)
	  y = y * x + poly_d[i];
	return y;
  };
  auto find = [&](oreal xl, oreal xr, oreal &x) {
	oreal yl = f(xl), yr = f(xr);
	if (std::abs(yl) < eps) {
	  x = xl;
	  return true;
	}
	if (std::abs(yr) < eps)
	  return false;
	if ((yl > 0) == (yr > 0))
	  return false;
	x = (xl + xr) / 2;
	x = Newton_solve(f, f_, x, 0, eps);
	return true;
  };
  if (n_d == -1)
	return -1;
  if (n_d == 0) {
	if ((f(-OREAL_MAX) > 0) == (f(OREAL_MAX) > 0))
	  return 0;
	return find(-OREAL_MAX, OREAL_MAX, roots[0]) ? 1 : 0;
  }
  j = 0;
  if (find(-OREAL_MAX, roots_d[0], roots[j]))
	++j;

  for (i = 0; i < n_d - 1; ++i)
	if (find(roots_d[i], roots_d[i + 1], roots[j]))
	  ++j;
  if (find(roots_d[n_d - 1], OREAL_MAX, roots[j]))
	++j;
  return j;
}

}// namespace ORealField

}// namespace ocean

#endif// OMATH_HPP
