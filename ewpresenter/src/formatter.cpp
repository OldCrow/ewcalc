#include "ewpresenter/formatter.h"
#include <cstdio>
#include <cmath>

namespace ewpresenter {

namespace {
    // At or above this magnitude, print in scientific notation. Fixed-point
    // %f of a large value needs one character per digit and overruns the
    // 64-byte buffers below, so snprintf would cut off digits and the unit.
    constexpr double kSciThreshold = 1.0e12;

    bool use_sci(double value) noexcept { return std::abs(value) >= kSciThreshold; }

    // Format a double with a given number of decimal places and a unit label.
    std::string fmt(double value, int decimals, const char* unit) {
        // Normalize IEEE 754 negative zero so it never renders as "-0.0".
        // cppcheck-suppress duplicateConditionalAssign
        // -0.0 == 0.0 is true, but assigning 0.0 flips the sign bit; not a no-op.
        if (value == 0.0) value = 0.0;
        char buf[64];
        if (use_sci(value))
            std::snprintf(buf, sizeof(buf), "%.*e %s", decimals, value, unit);
        else
            std::snprintf(buf, sizeof(buf), "%.*f %s", decimals, value, unit);
        return buf;
    }
} // namespace

std::string format_dbm(Dbm value, int decimals) {
    return fmt(value.value, decimals, "dBm");
}

std::string format_dbw(Dbw value, int decimals) {
    return fmt(value.value, decimals, "dBW");
}

static constexpr double kWattsDisplayThreshold = 1.0;    ///< Display in mW below this.
static constexpr double kMilliwattsPerWatt      = 1000.0; ///< Scale factor mW → W.
static constexpr double kPercentMultiplier      = 100.0;  ///< Fraction → percent.

std::string format_watts(Watts value) {
    // Auto-scale: display in mW if < 1 W
    if (std::abs(value.value) < kWattsDisplayThreshold && value.value != 0.0) {
        return fmt(value.value * kMilliwattsPerWatt, 3, "mW");
    }
    return fmt(value.value, 3, "W");
}

std::string format_db(Db value, int decimals) {
    return fmt(value.value, decimals, "dB");
}

std::string format_dbsm(Dbsm value, int decimals) {
    return fmt(value.value, decimals, "dBsm");
}

std::string format_mhz(Mhz value, int decimals) {
    return fmt(value.value, decimals, "MHz");
}

std::string format_ghz(Ghz value, int decimals) {
    return fmt(value.value, decimals, "GHz");
}

std::string format_km(Km value, int decimals) {
    return fmt(value.value, decimals, "km");
}

std::string format_m(Meters value, int decimals) {
    return fmt(value.value, decimals, "m");
}

std::string format_degrees(Degrees value, int decimals) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f\xc2\xb0",   // UTF-8 degree sign
                  decimals, value.value);
    return buf;
}

static constexpr double kMillisThreshold = 1.0;     ///< Display in ms below this (s).
static constexpr double kMicrosThreshold = 1.0e-3;  ///< Display in µs below this (s).
static constexpr double kKiloThreshold   = 1.0e3;   ///< Display in kHz at/above this (Hz).
static constexpr double kMegaThreshold   = 1.0e6;   ///< Display in MHz at/above this (Hz).

std::string format_seconds(Seconds value) {
    // Auto-scale: s → ms → µs, three significant-ish decimals per band.
    const double s = value.value;
    if (std::abs(s) < kMicrosThreshold && s != 0.0) {
        return fmt(s * 1.0e6, 1, "\xc2\xb5s");   // UTF-8 micro sign
    }
    if (std::abs(s) < kMillisThreshold && s != 0.0) {
        return fmt(s * 1.0e3, 1, "ms");
    }
    return fmt(s, 3, "s");
}

std::string format_hz(double hz) {
    // Auto-scale: Hz → kHz → MHz.
    if (std::abs(hz) >= kMegaThreshold) {
        return fmt(hz / kMegaThreshold, 2, "MHz");
    }
    if (std::abs(hz) >= kKiloThreshold) {
        return fmt(hz / kKiloThreshold, 2, "kHz");
    }
    return fmt(hz, 2, "Hz");
}

std::string format_mps(double m_s, int decimals) {
    return fmt(m_s, decimals, "m/s");
}

std::string format_percent(double fraction, int decimals) {
    return fmt(fraction * kPercentMultiplier, decimals, "%");
}

std::string format_count(double value, int decimals) {
    // Trailing-space trim: fmt() appends " <unit>"; with an empty unit that
    // leaves a trailing space, so format directly instead.
    // cppcheck-suppress duplicateConditionalAssign
    // -0.0 == 0.0 is true, but assigning 0.0 flips the sign bit; not a no-op.
    if (value == 0.0) value = 0.0;
    char buf[64];
    if (use_sci(value))
        std::snprintf(buf, sizeof(buf), "%.*e", decimals, value);
    else
        std::snprintf(buf, sizeof(buf), "%.*f", decimals, value);
    return buf;
}

std::string format_regime(bool two_ray) noexcept {
    return two_ray ? "2-ray" : "LOS";
}

std::string format_kelvin(Kelvin value, int decimals) {
    return fmt(value.value, decimals, "K");
}

} // namespace ewpresenter
