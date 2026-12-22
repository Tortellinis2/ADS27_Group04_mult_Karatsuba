#pragma once
#include "limb_buffer.hpp"
#include "ADS_metrics.hpp"
#include <cstddef>
#include <cstdint>

LimbBuffer multiply(const LimbBuffer& a, const LimbBuffer& b, heritage::MultiplicationMetrics& m);

// Precondition: r points to a zero-initialized buffer of at least na + nb limbs
// (or at least na limbs when nb == 0). Does not alias a or b.
void schoolbook_raw(const std::uint64_t* a, std::size_t na,
                    const std::uint64_t* b, std::size_t nb,
                    std::uint64_t* r, heritage::MultiplicationMetrics& m);
