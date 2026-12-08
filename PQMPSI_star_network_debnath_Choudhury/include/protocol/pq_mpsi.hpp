#pragma once

#include "common/types.hpp"
#include "protocol/bloom_filter.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pqmpsi {

struct ProtocolResult {
    std::vector<Element> intersection_candidates;
    std::vector<std::uint64_t> party_computation_microseconds;
    std::size_t bloom_bits_per_party;
    std::size_t bloom_hash_count;
    std::uint64_t total_computation_microseconds;
    std::uint64_t wall_microseconds;
    std::uint64_t request_bytes;
    std::uint64_t response_bytes;
    std::uint64_t decryption_share_bytes;
    std::uint64_t estimated_total_communication_bytes;
};

ProtocolResult run_protocol_simulation(
    const Inputs& inputs,
    double false_positive_rate,
    std::uint64_t simulated_ciphertext_bytes = 512,
    std::uint64_t simulated_share_bytes = 64);

Inputs make_test_inputs(
    std::size_t party_count,
    std::size_t set_size,
    std::size_t intersection_size);

} // namespace pqmpsi
