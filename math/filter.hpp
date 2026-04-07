/**
 * @file    filter.hpp
 * @brief   Concrete digital filter implementations:
 *          IdentityFilter, ButterworthFilter, KalmanFilter, OptimizedKalmanFilter.
 * @author  Oscilla
 * @date    2026-04-07
 */

#pragma once

#include "dsp.hpp"

namespace oscilla::math {

// ================================================================
//  Identity filter (passthrough)
// ================================================================

/**
 * @brief Passthrough filter -- output equals the most recent input sample.
 *
 * @tparam T sample type, defaults to double
 */
template <class T = double>
class IdentityFilter : public DigitalFilter<T> {
public:
    IdentityFilter() : DigitalFilter<T>(1, FilterType::None) {}

protected:
    void filter() override {
        this->yn_ = this->x_[0];
    }
};

// ================================================================
//  Butterworth low-pass filter
// ================================================================

/**
 * @brief 4th-order Butterworth low-pass IIR filter.
 *
 * Pre-computed coefficients for 9 normalised cutoff-frequency bands
 * (0.05 through 0.90 in steps of 0.1).  Call set(wc) to select the
 * band, where wc is the normalised digital cutoff frequency in (0, 1).
 *
 * @tparam T sample type, defaults to double
 */
template <class T = double>
class ButterworthFilter : public ConvFilter<T> {
public:
    ButterworthFilter() : ConvFilter<T>(N + 1, N) {}

    /**
     * @brief Construct and immediately select a cutoff band.
     * @param wc Normalised cutoff frequency in (0, 1).
     */
    explicit ButterworthFilter(double wc) : ConvFilter<T>(N + 1, N) { set(wc); }

    /**
     * @brief Select the coefficient set closest to the given cutoff frequency.
     * @param wc Normalised digital cutoff frequency in (0, 1).
     */
    void set(double wc) {
        if (wc <= 0.1) {
            ConvFilter<T>::set_a(A1);
            ConvFilter<T>::set_b(B1);
        } else if (wc <= 0.2) {
            ConvFilter<T>::set_a(A2);
            ConvFilter<T>::set_b(B2);
        } else if (wc <= 0.3) {
            ConvFilter<T>::set_a(A3);
            ConvFilter<T>::set_b(B3);
        } else if (wc <= 0.4) {
            ConvFilter<T>::set_a(A4);
            ConvFilter<T>::set_b(B4);
        } else if (wc <= 0.5) {
            ConvFilter<T>::set_a(A5);
            ConvFilter<T>::set_b(B5);
        } else if (wc <= 0.6) {
            ConvFilter<T>::set_a(A6);
            ConvFilter<T>::set_b(B6);
        } else if (wc <= 0.7) {
            ConvFilter<T>::set_a(A7);
            ConvFilter<T>::set_b(B7);
        } else if (wc <= 0.8) {
            ConvFilter<T>::set_a(A8);
            ConvFilter<T>::set_b(B8);
        } else {
            ConvFilter<T>::set_a(A9);
            ConvFilter<T>::set_b(B9);
        }
    }

private:
    static constexpr std::size_t N = 4;

    // --- IIR feedback coefficients (a) per frequency band ---------------
    static constexpr double A1[] = {-3.180639, 3.861194, -2.112155, 0.438265};
    static constexpr double A2[] = {-2.369513, 2.313988, -1.054665, 0.187379};
    static constexpr double A3[] = {-1.570399, 1.275613, -0.484403, 0.076197};
    static constexpr double A4[] = {-0.782095, 0.679979, -0.182676, 0.030119};
    static constexpr double A5[] = {0.000000, 0.486029, 0.000000, 0.017665};
    static constexpr double A6[] = {0.782095, 0.679979, 0.182676, 0.030119};
    static constexpr double A7[] = {1.570399, 1.275613, 0.484403, 0.076197};
    static constexpr double A8[] = {2.369513, 2.313988, 1.054665, 0.187379};
    static constexpr double A9[] = {3.180639, 3.861194, 2.112155, 0.438265};

    // --- FIR feedforward coefficients (b) per frequency band ------------
    static constexpr double B1[] = {0.000417, 0.001666, 0.002500, 0.001666, 0.000417};
    static constexpr double B2[] = {0.004824, 0.019297, 0.028946, 0.019297, 0.004824};
    static constexpr double B3[] = {0.018563, 0.074252, 0.111378, 0.074252, 0.018563};
    static constexpr double B4[] = {0.046583, 0.186332, 0.279497, 0.186332, 0.046583};
    static constexpr double B5[] = {0.093981, 0.375923, 0.563885, 0.375923, 0.093981};
    static constexpr double B6[] = {0.167179, 0.668717, 1.003076, 0.668717, 0.167179};
    static constexpr double B7[] = {1.570399, 1.275613, 0.484403, 0.076197};
    static constexpr double B8[] = {0.432847, 1.731387, 2.597080, 1.731387, 0.432847};
    static constexpr double B9[] = {0.662016, 2.648063, 3.972095, 2.648063, 0.662016};
};

// ================================================================
//  Kalman filter
// ================================================================

/**
 * @brief Scalar Kalman filter with linear prediction.
 *
 * Uses a second-order extrapolation (2*x[1] - x[0]) as the a-priori
 * estimate and adapts the Kalman gain from a running variance of the
 * prior error.
 *
 * @tparam T sample type, defaults to double
 */
template <class T = double>
class KalmanFilter : public DigitalFilter<T> {
protected:
    void filter() override {
        auto& c = this->x_;
        // Prediction (a-priori estimate)
        auto ck_prior = T(2) * c[1] - c[0];
        // Correction (a-posteriori estimate)
        auto ck = ck_prior + q_ * (zk_ - ck_prior);
        // Update
        this->yn_ = ck;
        auto ek_prior = zk_ - ck_prior;  // prior error
        ek_prior *= ek_prior;             // squared prior error
        sum_ek_2_ -= ek_2_.front();
        ek_2_.pop_front();
        sum_ek_2_ += ek_prior;
        ek_2_.push_back(ek_prior);
        auto d_ek = sum_ek_2_ / static_cast<T>(ek_2_.capacity()); // prior error variance
        q_ = d_ek / (d_ek + delta_b_);                            // Kalman gain
    }

public:
    using size_type = std::size_t;

    KalmanFilter() : DigitalFilter<T>(2) {}

    /**
     * @brief Construct and configure the Kalman filter.
     * @param delta_b Instrument error (measurement noise).
     * @param length  Window length for prior-error variance estimation.
     */
    explicit KalmanFilter(T delta_b, size_type length = 10)
        : DigitalFilter<T>(2) { set(delta_b, length); }

    /**
     * @brief Configure the Kalman filter parameters.
     * @param delta_b Instrument error (measurement noise).
     * @param length  Window length for prior-error variance estimation.
     */
    void set(T delta_b, size_type length = 10) {
        q_ = T(1);
        delta_b_ = delta_b * delta_b;
        ek_2_.resize(length);
        sum_ek_2_ = T(0);
    }

    /// Resize the prior-error variance window.
    void resize(size_type len) override {
        ek_2_.resize(len);
        sum_ek_2_ = T(0);
    }

    /// Fill both the input window and Kalman state with a constant.
    void fill(const T& val) override {
        DigitalFilter<T>::fill(val);
        q_ = T(1);
        zk_ = val;
        ek_2_.fill(T(0));
        sum_ek_2_ = T(0);
    }

    /**
     * @brief Push a new measurement sample.
     *
     * On the very first call (when the error window is not yet full),
     * the error window is pre-filled with the measurement value to
     * avoid a cold-start transient.
     */
    void push(const T& val) override {
        zk_ = val;
        this->filtered_ = false;
        if (ek_2_.size() != ek_2_.capacity())
            ek_2_.fill(val);
    }

private:
    T q_ = T(1);          ///< Kalman gain
    T zk_ = T(0);         ///< Current measurement
    T delta_b_ = T(0);    ///< Squared instrument error
    T sum_ek_2_ = T(0);   ///< Running sum of squared prior errors

    RingBuffer<T> ek_2_;  ///< Sliding window of squared prior errors
};

// ================================================================
//  Optimized Kalman filter (Butterworth + Kalman)
// ================================================================

/**
 * @brief Combined Butterworth-Kalman filter.
 *
 * Uses the Butterworth filter output as the a-priori prediction instead
 * of linear extrapolation, then applies the Kalman correction step.
 *
 * @tparam T sample type, defaults to double
 */
template <class T = double>
class OptimizedKalmanFilter : public DigitalFilter<T> {
protected:
    void filter() override {
        // Prediction (a-priori) from Butterworth filter
        auto ck_prior = butterworth_.get();
        // Correction (a-posteriori)
        auto ck = ck_prior + q_ * (zk_ - ck_prior);
        // Update
        this->yn_ = ck;
        auto ek_prior = zk_ - ck_prior;  // prior error
        ek_prior *= ek_prior;             // squared prior error
        sum_ek_2_ -= ek_2_.front();
        ek_2_.pop_front();
        sum_ek_2_ += ek_prior;
        ek_2_.push_back(ek_prior);
        auto d_ek = sum_ek_2_ / static_cast<T>(ek_2_.capacity()); // prior error variance
        q_ = d_ek / (d_ek + delta_b_);                            // Kalman gain
    }

public:
    using size_type = std::size_t;

    /**
     * @brief Construct and configure the combined filter.
     * @param delta_b Instrument error (measurement noise).
     * @param wc      Normalised Butterworth cutoff frequency in (0, 1).
     * @param length  Window length for prior-error variance estimation.
     */
    OptimizedKalmanFilter(T delta_b, double wc, size_type length = 10)
        : DigitalFilter<T>(2) { set(delta_b, wc, length); }

    /**
     * @brief Configure all filter parameters.
     * @param delta_b Instrument error (measurement noise).
     * @param wc      Normalised Butterworth cutoff frequency in (0, 1).
     * @param length  Window length for prior-error variance estimation.
     */
    void set(T delta_b, double wc, size_type length = 10) {
        q_ = T(1);
        delta_b_ = delta_b * delta_b;
        ek_2_.resize(length);
        sum_ek_2_ = T(0);
        butterworth_.set(wc);
    }

    /// Resize the prior-error variance window.
    void resize(size_type len) override {
        ek_2_.resize(len);
        sum_ek_2_ = T(0);
    }

    /// Fill both the main filter, Kalman state, and Butterworth filter.
    void fill(const T& val) override {
        DigitalFilter<T>::fill(val);
        q_ = T(1);
        zk_ = val;
        ek_2_.fill(T(0));
        sum_ek_2_ = T(0);
        butterworth_.fill(val);
    }

    /**
     * @brief Push a new measurement sample.
     *
     * Feeds the sample to both the Butterworth pre-filter and the
     * Kalman correction stage.  On cold start (error window not full),
     * both the error window and the Butterworth filter are pre-filled.
     */
    void push(const T& val) override {
        zk_ = val;
        this->filtered_ = false;
        butterworth_.push(val);
        if (ek_2_.size() != ek_2_.capacity()) {
            ek_2_.fill(val);
            butterworth_.fill(val);
        }
    }

private:
    T q_ = T(1);          ///< Kalman gain
    T zk_ = T(0);         ///< Current measurement
    T delta_b_ = T(0);    ///< Squared instrument error
    T sum_ek_2_ = T(0);   ///< Running sum of squared prior errors

    ButterworthFilter<T> butterworth_;  ///< Butterworth pre-filter
    RingBuffer<T> ek_2_;                ///< Sliding window of squared prior errors
};

} // namespace oscilla::math
