/**
******************************************************************************
* @file    complex.hpp
* @brief   复数
* @author  透小犹
* @date    2023-3-25
******************************************************************************
* @interface
* struct complex
* {
*      T Re;
*      T Im;
* --------Constructors--------
*      complex();
*      complex(T Re, T Im);
* --------Operations--------
*      complex operator+(complex const &z);
*      complex operator-(complex const &z);
*      complex operator*(complex const &z);
*      complex operator/(complex const &z);
*      complex &operator+=(complex const &z);
*      complex &operator-=(complex const &z);
*      complex &operator*=(complex const &z);
*      complex &operator/=(complex const &z);
*      complex operator+(T z) const;
*      complex operator-(T z) const;
*      complex operator*(T z) const;
*      complex operator/(T z) const;
*      complex &operator+=(T z);
*      complex &operator-=(T z);
*      complex &operator*=(T z);
*      complex &operator/=(T z);
*      complex operator-() const;
*      complex conj() const;
* };
*
* complex make_complex(T A, T Theta);
******************************************************************************
*/

#ifndef COMPLEX_HPP
#define COMPLEX_HPP

#include <cmath>

namespace ocean {

    template<class T = double>
    struct complex {
        T Re;
        T Im;

        /*--------Constructors--------*/
        constexpr complex() noexcept: Re(0), Im(0) {}

        constexpr complex(const T &Re, const T &Im = 0) noexcept: Re(Re), Im(Im) {}

        /*--------Operations--------*/
        complex operator+(complex const &z) const {
            return {Re + z.Re, Im + z.Im};
        }

        complex operator-(complex const &z) const {
            return {Re - z.Re, Im - z.Im};
        }

        complex operator*(complex const &z) const {
            return {Re * z.Re - Im * z.Im, Re * z.Im + Im * z.Re};
        }

        complex operator/(complex const &z) const {
            T A = z.Re * z.Re + z.Im * z.Im;
            return {(Re * z.Re + Im * z.Im) / A, (Im * z.Re - Re * z.Im) / A};
        }

        complex &operator+=(complex const &z) {
            Re += z.Re;
            Im += z.Im;
            return *this;
        }

        complex &operator-=(complex const &z) {
            Re -= z.Re;
            Im -= z.Im;
            return *this;
        }

        complex &operator*=(complex const &z) {
            T r = Re * z.Re - Im * z.Im;
            Im = Re * z.Im + Im * z.Re;
            Re = r;
            return *this;
        }

        complex &operator/=(complex const &z) {
            T A = z.Re * z.Re + z.Im * z.Im;
            *this *= complex(z.Re / A, -z.Im / A);
            return *this;
        }

        complex operator+(T z) const {
            return {Re + z, Im};
        }

        complex operator-(T z) const {
            return {Re - z, Im};
        }

        complex operator*(T z) const {
            return {Re * z, Im * z};
        }

        complex operator/(T z) const {
            return {Re / z, Im / z};
        }

        complex &operator+=(T z) {
            Re += z;
            return *this;
        }

        complex &operator-=(T z) {
            Re -= z;
            return *this;
        }

        complex &operator*=(T z) {
            Re *= z;
            Im *= z;
            return *this;
        }

        complex &operator/=(T z) {
            Re /= z;
            Im /= z;
            return *this;
        }

        complex operator-() const {
            return {-Re, -Im};
        }

        complex conj() const {
            return {Re, -Im};
        }
    };

    template<class T = double>
    complex<T> make_complex(T A, T Theta) {
        return {A * cos(Theta), A * sin(Theta)};
    }

}// namespace ocean

#endif// COMPLEX_HPP
