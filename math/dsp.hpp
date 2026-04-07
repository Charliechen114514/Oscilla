/**
 * @file    dsp.hpp
 * @brief   Digital signal processing: DFT, FFT, circular convolution,
 *          and digital filter base classes.
 * @author  Oscilla
 * @date    2026-04-07
 *
 * Design notes
 * ------------
 * All classes are templates that only support default construction.
 * Following a "space for time" philosophy, memory is allocated once in
 * set() and reused for subsequent calls.
 *
 * Common interface
 *   set(...)   -- initialise (or re-initialise) the object
 *   clear()    -- release all allocated memory / reset state
 *
 * Class listing
 *   DFT<T>            -- Discrete Fourier Transform
 *   RDFT<T>           -- Real-valued DFT
 *   FFT<T>            -- Fast Fourier Transform (inherits DFT)
 *   RFFT<T>           -- Real-valued FFT
 *   CircularConv<T>   -- Circular convolution
 *   FilterType        -- Enumeration of filter types
 *   DigitalFilter<T>  -- Abstract base class for digital filters
 *   ConvFilter<T>     -- Convolution-based digital filter (IIR/FIR)
 */

#pragma once

#include "matrix.hpp"
#include "ring_buffer.hpp"

#include <cmath>
#include <complex>
#include <initializer_list>
#include <memory>
#include <numbers>

namespace oscilla::math {

// ----------------------------------------------------------------
//  Constants
// ----------------------------------------------------------------

/// Pi to full long-double precision.
inline constexpr double kPi =
    3.141592653589793238462643383279502884197169399375105820974944592307816406286;

// ================================================================
//  Discrete Fourier Transform
// ================================================================

/**
 * @brief Discrete Fourier Transform (brute-force, O(n^2)).
 *
 * @tparam T floating-point type, defaults to double
 */
template <class T = double>
class DFT {
public:
    using size_type = std::size_t;

    DFT() = default;

    /**
     * @brief Initialise the DFT transform matrix.
     * @param n   Transform length.
     * @param inv True for inverse DFT, false for forward DFT.
     */
    void set(size_type n, bool inv = false) {
        if (n == n_ && inv == inverse_)
            return;
        f_.reshape(n, n);
        n_ = n;
        inverse_ = inv;
        if (inv) {
            for (size_type k = 0; k < n; ++k)
                for (size_type i = 0; i < n; ++i)
                    f_(k, i) = std::complex<T>(
                        std::cos(2.0 * kPi * k * i / n),
                        std::sin(2.0 * kPi * k * i / n));
        } else {
            for (size_type k = 0; k < n; ++k)
                for (size_type i = 0; i < n; ++i)
                    f_(k, i) = std::complex<T>(
                        std::cos(2.0 * kPi * k * i / n),
                        -std::sin(2.0 * kPi * k * i / n));
        }
    }

    /**
     * @brief In-place DFT: xn is both input and output.
     * @param xn Complex array of length n_.
     */
    void transform(std::complex<T>* xn) {
        Matrix<std::complex<T>> xn_(n_, 1);
        for (size_type i = 0; i < n_; ++i)
            xn_[i] = xn[i];
        auto xk = f_ * xn_;
        if (inverse_)
            xk /= static_cast<T>(n_);
        for (size_type i = 0; i < n_; ++i)
            xn[i] = xk[i];
    }

    /**
     * @brief DFT with separate input and output buffers.
     * @param xn Input complex array of length n_.
     * @param xk Output complex array of length n_.
     */
    void transform(std::complex<T>* xn, std::complex<T>* xk) {
        Matrix<std::complex<T>> xn_(n_, 1);
        for (size_type i = 0; i < n_; ++i)
            xn_[i] = xn[i];
        auto xk_ = f_ * xn_;
        if (inverse_)
            xk_ /= static_cast<T>(f_.cols());
        for (size_type i = 0; i < f_.rows(); ++i)
            xk[i] = xk_[i];
    }

    /// Reset to default-constructed state.
    void clear() {
        n_ = 0;
        inverse_ = false;
        f_.clear();
    }

protected:
    size_type n_ = 0;
    bool inverse_ = false;
    Matrix<std::complex<T>> f_;
};

// ================================================================
//  Real-valued Discrete Fourier Transform
// ================================================================

/**
 * @brief Real-valued Discrete Fourier Transform (brute-force).
 *
 * @tparam T floating-point type, defaults to double
 */
template <class T = double>
class RDFT {
public:
    using size_type = std::size_t;

    /**
     * @brief Initialise the real-valued DFT.
     * @param n Transform length (number of real-valued samples).
     */
    void set(size_type n) {
        if (n == n_)
            return;
        f_.reshape((n >> 1) + 1, n);
        n_ = n;
        for (size_type k = 0; k < (n >> 1) + 1; ++k)
            for (size_type i = 0; i < n; ++i)
                f_(k, i) = std::complex<T>(
                    std::cos(2.0 * kPi * k * i / n),
                    -std::sin(2.0 * kPi * k * i / n));
    }

    /**
     * @brief Real-to-complex DFT.
     * @tparam U Container or array supporting operator[] with real values.
     * @param xn Real-valued input of length n_.
     * @param xk Output complex array of length n_.
     */
    template <class U>
    void transform(const U& xn, std::complex<T>* xk) {
        Matrix<std::complex<T>> xn_(n_, 1);
        for (size_type i = 0; i < n_; ++i)
            xn_[i] = std::complex<T>(xn[i], 0);
        auto xk_ = f_ * xn_;
        for (size_type i = 0; i < f_.rows(); ++i)
            xk[i] = xk_[i];
        for (size_type i = f_.rows(); i < n_; ++i)
            xk[i] = std::conj(xk_[n_ - i]);
    }

    /// Reset to default-constructed state.
    void clear() {
        n_ = 0;
        f_.clear();
    }

protected:
    size_type n_ = 0;

private:
    Matrix<std::complex<T>> f_;
};

// ================================================================
//  Fast Fourier Transform
// ================================================================

/**
 * @brief Fast Fourier Transform (Cooley-Tukey radix-2 decimation-in-time).
 *
 * Falls back to the base DFT class when the transform length is not a
 * power of two.
 *
 * @tparam T floating-point type, defaults to double
 */
template <class T = double>
class FFT : public DFT<T> {
public:
    using size_type = std::size_t;

    FFT() = default;

    /**
     * @brief Initialise the FFT.
     *
     * If n is not a power of two, falls back to brute-force DFT.
     *
     * @param n   Transform length.
     * @param inv True for inverse FFT.
     */
    void set(size_type n, bool inv = false) {
        if (n == this->n_ && inv == this->inverse_)
            return;
        if (n & (n - 1)) {
            DFT<T>::set(n, inv);
            return;
        }
        size_type i;
        if (this->n_ != n) {
            rev_ = std::make_unique<size_type[]>(n);
            wn_ = std::make_unique<std::complex<T>[]>(n >> 1);
        }
        this->n_ = n;
        this->inverse_ = inv;
        log2n_ = 0;
        while (n >>= 1)
            ++log2n_;
        n = size_type{1} << log2n_;
        rev_[0] = 0;
        double theta = -2.0 * kPi / n;
        --log2n_;
        for (i = 0; i < n; i++)
            rev_[i] = (rev_[i >> 1] >> 1) | ((i & 1) << log2n_);
        ++log2n_;
        n >>= 1;
        if (inv)
            theta = -theta;
        for (i = 0; i < n; i++)
            wn_[i] = std::polar<T>(T(1), static_cast<T>(i * theta));
    }

    /**
     * @brief In-place FFT.
     * @param xn Complex array of length n_; both input and output.
     */
    void transform(std::complex<T>* xn) {
        if (this->n_ & (this->n_ - 1)) {
            DFT<T>::transform(xn);
            return;
        }
        size_type i, j, k;
        std::complex<T> a, b;
        for (i = 0; i < this->n_; ++i)
            if (i < rev_[i])
                std::swap(xn[i], xn[rev_[i]]);
        for (i = 1; i < this->n_; i <<= 1)
            for (j = 0; j < this->n_; j += (i << 1)) {
                this->n_ >>= 1;
                for (k = 0; k < i; ++k) {
                    /* Butterfly operation */
                    a = xn[j + k];
                    b = xn[i + j + k] * wn_[k * this->n_ / i];
                    xn[j + k] = a + b;
                    xn[i + j + k] = a - b;
                }
                this->n_ <<= 1;
            }
        if (this->inverse_)
            for (i = 0; i < this->n_; i++)
                xn[i] /= static_cast<T>(this->n_);
    }

    /**
     * @brief FFT with separate input and output buffers.
     * @param xn Input complex array of length n_.
     * @param xk Output complex array of length n_.
     */
    void transform(std::complex<T>* xn, std::complex<T>* xk) {
        if (this->n_ & (this->n_ - 1)) {
            DFT<T>::transform(xn, xk);
            return;
        }
        size_type i, j, k;
        std::complex<T> a, b;
        if (xn == xk) {
            transform(xn);
            return;
        }
        for (i = 0; i < this->n_; ++i)
            xk[i] = xn[rev_[i]];
        for (i = 1; i < this->n_; i <<= 1)
            for (j = 0; j < this->n_; j += (i << 1)) {
                this->n_ >>= 1;
                for (k = 0; k < i; ++k) {
                    /* Butterfly operation */
                    a = xk[j + k];
                    b = xk[i + j + k] * wn_[k * this->n_ / i];
                    xk[j + k] = a + b;
                    xk[i + j + k] = a - b;
                }
                this->n_ <<= 1;
            }
        if (this->inverse_)
            for (i = 0; i < this->n_; i++)
                xk[i] /= static_cast<T>(this->n_);
    }

    /// Reset to default-constructed state, releasing twiddle factors.
    void clear() {
        DFT<T>::clear();
        wn_.reset();
        rev_.reset();
        log2n_ = 0;
    }

protected:
    std::unique_ptr<std::complex<T>[]> wn_;
    std::unique_ptr<size_type[]> rev_;
    size_type log2n_ = 0;
};

// ================================================================
//  Real-valued Fast Fourier Transform
// ================================================================

/**
 * @brief Real-valued FFT.
 *
 * For power-of-two lengths, packs two real signals into one complex FFT.
 * Falls back to RDFT for non-power-of-two lengths.
 *
 * @tparam T floating-point type, defaults to double
 */
template <class T = double>
class RFFT : public RDFT<T> {
public:
    using size_type = std::size_t;

    /**
     * @brief Initialise the real FFT.
     * @param n Number of real-valued samples (should be power of two for FFT).
     */
    void set(size_type n) {
        if (n == this->n_)
            return;
        if (n & (n - 1)) {
            RDFT<T>::set(n);
            return;
        }
        size_type i;
        n >>= 1;
        this->n_ = n;
        fft_.set(n, false);
        w2n_ = std::make_unique<std::complex<T>[]>(n);
        auto theta = -kPi / static_cast<double>(n);
        for (i = 0; i < n; i++)
            w2n_[i] = std::polar<T>(T(1), static_cast<T>(i * theta));
    }

    /**
     * @brief Real-to-complex FFT.
     * @tparam U Container or array supporting operator[] with real values.
     * @param xn Real-valued input of length 2 * n_.
     * @param xk Output complex array of length 2 * n_.
     */
    template <class U>
    void transform(const U& xn, std::complex<T>* xk) {
        if (this->n_ & (this->n_ - 1)) {
            RDFT<T>::transform(xn, xk);
            return;
        }
        size_type i;
        for (i = 0; i < this->n_; i++) {
            xk[i].real(xn[i << 1]);
            xk[i].imag(xn[(i << 1) + 1]);
        }
        fft_.transform(xk);
        xk[this->n_] = xk[0];
        /* X2(k) -- conjugate-antisymmetric component */
        for (i = 0; i < this->n_; i++)
            xk[i + this->n_] = (xk[i] - std::conj(xk[this->n_ - i])) / T(2);
        /* X1(k) -- conjugate-symmetric component */
        std::complex<T> z(T(0), T(1));
        for (i = 0; i < this->n_; i++) {
            xk[i] -= xk[i + this->n_];
            xk[i + this->n_] /= z;
        }
        /* X(k) = X1(k) + Wn(k) * X2(k) */
        for (i = 0; i < this->n_; i++)
            xk[i] += xk[i + this->n_] * w2n_[i];
        xk[this->n_] = xk[0] - xk[this->n_] * T(2);
        /* X(2N-k) == conj(X(k)) */
        for (i = 1; i < this->n_; i++)
            xk[(this->n_ << 1) - i] = std::conj(xk[i]);
    }

    /// Reset to default-constructed state.
    void clear() {
        RDFT<T>::clear();
        fft_.clear();
        w2n_.reset();
    }

private:
    FFT<T> fft_;
    std::unique_ptr<std::complex<T>[]> w2n_;
};

// ================================================================
//  Circular Convolution
// ================================================================

/**
 * @brief Circular (periodic) convolution.
 *
 * Uses FFT-based convolution when the length is a power of two;
 * otherwise falls back to O(n^2) brute-force.
 *
 * @tparam T floating-point type, defaults to double
 */
template <class T = double>
class CircularConv {
public:
    using size_type = std::size_t;

    CircularConv() = default;

    /**
     * @brief Initialise for convolution length n.
     * @param n Convolution length.
     */
    void set(size_type n) {
        if (n == n_)
            return;

        n_ = n;
        inner_.reset();

        if (n & (n - 1))
            return;

        inner_ = std::make_unique<InnerData>();
        inner_->fft_.set(n);
        inner_->ifft_.set(n, true);
        inner_->xk1 = std::make_unique<std::complex<T>[]>(n);
        inner_->xk2 = std::make_unique<std::complex<T>[]>(n);
    }

    /// Reset to default-constructed state.
    void clear() {
        n_ = 0;
        inner_.reset();
    }

    /**
     * @brief Compute circular convolution: xn = xn1 (*) xn2.
     * @param xn1 Input complex array of length n_.
     * @param xn2 Input complex array of length n_.
     * @param xn  Output complex array of length n_.
     */
    void conv(std::complex<T>* xn1, std::complex<T>* xn2, std::complex<T>* xn) {
        if (!inner_) {
            /* Brute-force O(n^2) */
            for (size_type n = 0; n < n_; ++n) {
                xn[n] = std::complex<T>(0, 0);
                for (size_type m = 0; m < n_; ++m)
                    xn[n] = xn[n] + xn1[m] * xn2[(n_ + n - m) % n_];
            }
            return;
        }
        /* Fast O(n log n) via convolution theorem */
        inner_->fft_.transform(xn1, inner_->xk1.get());
        inner_->fft_.transform(xn2, inner_->xk2.get());
        for (size_type i = 0; i < n_; ++i)
            inner_->xk1[i] = inner_->xk1[i] * inner_->xk2[i];
        inner_->ifft_.transform(inner_->xk1.get(), xn);
    }

private:
    size_type n_ = 0;

    /** Internal data for FFT-based fast convolution. */
    struct InnerData {
        FFT<T> fft_, ifft_;
        std::unique_ptr<std::complex<T>[]> xk1, xk2;
    };
    std::unique_ptr<InnerData> inner_;
};

// ================================================================
//  Filter type enumeration
// ================================================================

/// Enumeration of digital filter types.
enum class FilterType {
    None,     ///< No filtering / passthrough
    LowPass,  ///< Low-pass filter
    HighPass, ///< High-pass filter
    BandPass, ///< Band-pass filter
    BandStop, ///< Band-stop (notch) filter
    AllPass,  ///< All-pass filter
    Unknown   ///< Unknown filter type
};

// ================================================================
//  Digital filter base class
// ================================================================

/**
 * @brief Abstract base class for all digital filters.
 *
 * @tparam T sample type, defaults to double
 */
template <typename T = double>
class DigitalFilter {
protected:
    RingBuffer<T> x_;         ///< Input sample window
    FilterType type_ = FilterType::None; ///< Filter type
    T yn_ = T(0);             ///< Most recent filter output
    bool filtered_ = false;   ///< True when yn_ is up to date

    /// Pure virtual: compute the filter output from the current window.
    virtual void filter() = 0;

public:
    using size_type = std::size_t;

    DigitalFilter() = default;

    /**
     * @brief Construct with a given window length and type.
     * @param len  Window length.
     * @param type Filter type.
     * @param init Initial value to fill the window with.
     */
    explicit DigitalFilter(size_type len, FilterType type = FilterType::LowPass, const T& init = T(0))
        : x_(len), type_(type), filtered_(false) {
        x_.fill(init);
    }

    virtual ~DigitalFilter() = default;

    /// Returns the input window length (capacity).
    [[nodiscard]] size_type length() const { return x_.capacity(); }

    /// Returns the filter type.
    [[nodiscard]] FilterType type() const { return type_; }

    /// Resize the input window (invalidates current filter state).
    virtual void resize(size_type len) {
        x_.resize(len);
        filtered_ = false;
    }

    /// Fill the input window with a constant value.
    virtual void fill(const T& val) {
        x_.fill(val);
        filtered_ = false;
    }

    /// Push a new sample into the input window.
    virtual void push(const T& val) {
        x_.push_back(val);
        filtered_ = false;
    }

    /**
     * @brief Get the filtered output (lazy evaluation).
     *
     * Calls filter() only when the state is stale.
     */
    virtual T get() {
        if (!filtered_) {
            filter();
            filtered_ = true;
        }
        return yn_;
    }
};

// ================================================================
//  Convolution-based filter (IIR / FIR)
// ================================================================

/**
 * @brief IIR/FIR filter implemented via difference equation.
 *
 * The difference equation is:
 *   y(n) = sum_{i=0}^{M-1} b[i]*x(n-i) - sum_{i=0}^{N-1} a[i]*y(n-i)
 *
 * @tparam T sample type, defaults to double
 */
template <typename T = double>
class ConvFilter : public DigitalFilter<T> {
public:
    using size_type = std::size_t;

protected:
    RingBuffer<T> y_;                      ///< Output sample window
    std::unique_ptr<T[]> a_, b_;           ///< IIR (a) and FIR (b) coefficients

    void filter() override {
        auto& x = this->x_;
        auto m = x.capacity();  // FIR length (number of b coefficients)
        auto n = y_.capacity(); // IIR order (number of a coefficients)
        auto& yn = this->yn_;
        yn = T(0);
        for (size_type i = 0; i < m; ++i)
            yn = yn + b_[i] * x[m - i - 1];
        for (size_type i = 0; i < n; ++i)
            yn = yn - a_[i] * y_[n - i - 1];
    }

public:
    ConvFilter() = default;

    /**
     * @brief Construct with FIR-only (no IIR feedback).
     * @param len  Number of FIR taps (b coefficients).
     * @param type Filter type.
     * @param init Initial fill value.
     */
    explicit ConvFilter(size_type len, FilterType type = FilterType::LowPass, const T& init = T(0))
        : DigitalFilter<T>(len, type, init), y_(len), b_(std::make_unique<T[]>(len)) {}

    /**
     * @brief Construct with both FIR and IIR orders.
     * @param len   Number of FIR taps (b coefficients).
     * @param order Number of IIR feedback taps (a coefficients).
     * @param type  Filter type.
     * @param init  Initial fill value.
     */
    ConvFilter(size_type len, size_type order, FilterType type = FilterType::LowPass, const T& init = T(0))
        : DigitalFilter<T>(len, type, init), y_(order), a_(std::make_unique<T[]>(order)),
          b_(std::make_unique<T[]>(len)) {}

    /**
     * @brief Set IIR (feedback) coefficients from a raw pointer.
     * @param a Pointer to coefficient array of length order().
     */
    void set_a(const T* a) {
        auto n = y_.capacity();
        for (size_type i = 0; i < n; ++i)
            a_[i] = a[i];
    }

    /**
     * @brief Set IIR (feedback) coefficients from an initializer list.
     * @param a Initializer list of coefficients.
     */
    void set_a(std::initializer_list<T> a) {
        size_type i = 0;
        for (auto& val : a)
            a_[i++] = val;
    }

    /**
     * @brief Set FIR (feedforward) coefficients from a raw pointer.
     * @param b Pointer to coefficient array of length length().
     */
    void set_b(const T* b) {
        auto m = this->length();
        for (size_type i = 0; i < m; ++i)
            b_[i] = b[i];
    }

    /**
     * @brief Set FIR (feedforward) coefficients from an initializer list.
     * @param b Initializer list of coefficients.
     */
    void set_b(std::initializer_list<T> b) {
        size_type i = 0;
        for (auto& val : b)
            b_[i++] = val;
    }

    /// Returns the IIR feedback order (number of a coefficients).
    [[nodiscard]] size_type order() const { return y_.capacity(); }

    /// Resize the FIR part only (IIR order unchanged, resets coefficients).
    void resize(size_type len) override {
        resize(len, 0);
    }

    /**
     * @brief Resize both FIR and IIR parts.
     * @param len   New FIR tap count.
     * @param order New IIR order.
     */
    void resize(size_type len, size_type order) {
        if (order != y_.capacity()) {
            y_.resize(order);
            a_ = std::make_unique<T[]>(order);
        }
        if (len != this->length()) {
            DigitalFilter<T>::resize(len);
            b_ = std::make_unique<T[]>(len);
        }
    }

    /// Fill both input and output windows with a constant value.
    void fill(const T& val) override {
        DigitalFilter<T>::fill(val);
        y_.fill(val);
    }

    /**
     * @brief Push a new sample, run the filter, and store the result.
     *
     * After pushing, filter() is called immediately and the result is
     * pushed into the output window so it is available for the next
     * iteration's feedback path.
     */
    void push(const T& val) override {
        DigitalFilter<T>::push(val);
        filter();
        y_.push_back(this->yn_);
        this->filtered_ = true;
    }
};

} // namespace oscilla::math
