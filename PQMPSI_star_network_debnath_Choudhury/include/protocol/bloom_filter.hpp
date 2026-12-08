#pragma once

#include "common/types.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pqmpsi {

class BloomFilter {
public:
    BloomFilter(std::size_t bit_count, std::size_t hash_count);

    void add(const Element& element);
    bool possibly_contains(const Element& element) const;
    std::size_t bit_count() const noexcept;
    std::size_t hash_count() const noexcept;
    bool bit(std::size_t index) const;
    void set_bit(std::size_t index, bool value);
    std::vector<std::size_t> positions(const Element& element) const;

private:
    std::vector<std::uint8_t> bits_;
    std::size_t hash_count_;

};

struct BloomFilterParameters {
    std::size_t bit_count;
    std::size_t hash_count;
};

BloomFilterParameters optimal_bloom_filter_parameters(
    std::size_t expected_elements,
    double false_positive_rate);

} // namespace pqmpsi
