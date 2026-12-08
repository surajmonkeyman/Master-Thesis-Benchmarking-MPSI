#include "protocol/bloom_filter.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace pqmpsi {
namespace {

std::uint64_t fnv1a(const Element& element) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char byte : element) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return hash;
}

std::uint64_t mix(std::uint64_t value) {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

} // namespace

BloomFilter::BloomFilter(std::size_t bit_count, std::size_t hash_count)
    : bits_(bit_count, 1), hash_count_(hash_count) {
    if (bit_count == 0 || hash_count == 0) {
        throw std::invalid_argument("Bloom filter dimensions must be positive");
    }
}

void BloomFilter::add(const Element& element) {
    for (const auto position : positions(element)) {
        set_bit(position, false);
    }
}

bool BloomFilter::possibly_contains(const Element& element) const {
    for (const auto position : positions(element)) {
        if (bit(position)) {
            return false;
        }
    }
    return true;
}

std::size_t BloomFilter::bit_count() const noexcept {
    return bits_.size();
}

std::size_t BloomFilter::hash_count() const noexcept {
    return hash_count_;
}

bool BloomFilter::bit(std::size_t index) const {
    return bits_.at(index) != 0;
}

void BloomFilter::set_bit(std::size_t index, bool value) {
    bits_.at(index) = value ? 1 : 0;
}

std::vector<std::size_t> BloomFilter::positions(const Element& element) const {
    const std::uint64_t first = mix(fnv1a(element));
    const std::uint64_t second = mix(first) | 1U;
    std::vector<std::size_t> result;
    result.reserve(hash_count_);
    for (std::size_t i = 0; i < hash_count_; ++i) {
        const std::uint64_t position =
            first + static_cast<std::uint64_t>(i) * second;
        result.push_back(static_cast<std::size_t>(position % bits_.size()));
    }
    return result;
}

BloomFilterParameters optimal_bloom_filter_parameters(
    std::size_t expected_elements,
    double false_positive_rate) {
    if (expected_elements == 0) {
        throw std::invalid_argument("Expected element count must be positive");
    }
    if (!std::isfinite(false_positive_rate) ||
        false_positive_rate <= 0.0 || false_positive_rate >= 1.0) {
        throw std::invalid_argument("False-positive rate must be between 0 and 1");
    }

    const double n = static_cast<double>(expected_elements);
    const double m = -n * std::log(false_positive_rate) /
                     (std::log(2.0) * std::log(2.0));
    if (m > static_cast<double>(std::numeric_limits<std::size_t>::max())) {
        throw std::overflow_error("Bloom filter size exceeds addressable memory");
    }

    const auto bit_count = static_cast<std::size_t>(std::ceil(m));
    const double k = (static_cast<double>(bit_count) / n) * std::log(2.0);
    const auto hash_count = static_cast<std::size_t>(std::round(k));
    return {bit_count, hash_count == 0 ? 1 : hash_count};
}

} // namespace pqmpsi
