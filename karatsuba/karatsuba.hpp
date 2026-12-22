#pragma once
#include "limb_buffer.hpp"
#include "ADS_metrics.hpp"
#include <cstddef>

constexpr std::size_t kKaratsubaThreshold = 32;
static_assert(kKaratsubaThreshold >= 4, "Karatsuba: threshold must be >= 4 to ensure termination");

// Precondition: threshold >= 4 (enforced by assert and clamped to 4 under -DNDEBUG).
LimbBuffer karatsuba(const LimbBuffer& a, const LimbBuffer& b,
                     heritage::MultiplicationMetrics& m,
                     std::size_t threshold = kKaratsubaThreshold);
