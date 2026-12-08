#include "protocol/pq_mpsi.hpp"

#include "crypto/crypto_interface.hpp"

#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <utility>

namespace pqmpsi {
namespace {

using Clock = std::chrono::steady_clock;

std::uint64_t elapsed_microseconds(Clock::time_point start, Clock::time_point end) {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());
}

void validate_inputs(const Inputs& inputs) {
    if (inputs.size() < 2) {
        throw std::invalid_argument("At least two parties are required");
    }
    for (const auto& input : inputs) {
        if (input.empty()) {
            throw std::invalid_argument("Party input sets must not be empty");
        }
    }
}

std::uint64_t checked_product(
    std::size_t left,
    std::size_t middle,
    std::uint64_t right) {
    if (left != 0 && middle > std::numeric_limits<std::uint64_t>::max() / left) {
        throw std::overflow_error("Communication estimate overflow");
    }
    const std::uint64_t partial = static_cast<std::uint64_t>(left) * middle;
    if (right != 0 &&
        partial > std::numeric_limits<std::uint64_t>::max() / right) {
        throw std::overflow_error("Communication estimate overflow");
    }
    return partial * right;
}

} // namespace

ProtocolResult run_protocol_simulation(
    const Inputs& inputs,
    double false_positive_rate,
    std::uint64_t simulated_ciphertext_bytes,
    std::uint64_t simulated_share_bytes) {
    validate_inputs(inputs);
    const auto max_input_size = std::max_element(
        inputs.begin(), inputs.end(),
        [](const PartyInput& left, const PartyInput& right) {
            return left.size() < right.size();
        })->size();
    const auto parameters =
        optimal_bloom_filter_parameters(max_input_size, false_positive_rate);
    const auto wall_start = Clock::now();

    std::vector<std::uint64_t> party_times(inputs.size(), 0);
    std::vector<std::vector<SimulatedCiphertext>> encrypted_filters(inputs.size());
    const SimulationCrypto crypto;

    for (std::size_t party = 1; party < inputs.size(); ++party) {
        const auto start = Clock::now();
        BloomFilter filter(parameters.bit_count, parameters.hash_count);
        for (const auto& element : inputs[party]) {
            filter.add(element);
        }

        auto& encrypted_filter = encrypted_filters[party];
        encrypted_filter.reserve(filter.bit_count());
        for (std::size_t bit_index = 0; bit_index < filter.bit_count(); ++bit_index) {
            encrypted_filter.push_back(crypto.encrypt_bit(filter.bit(bit_index)));
        }
        party_times[party] = elapsed_microseconds(start, Clock::now());
    }

    const auto designated_start = Clock::now();
    std::vector<Element> candidates;
    const BloomFilter position_helper(parameters.bit_count, parameters.hash_count);
    for (const auto& element : inputs.front()) {
        SimulatedCiphertext combined{0};
        const auto element_positions = position_helper.positions(element);
        for (std::size_t party = 1; party < inputs.size(); ++party) {
            for (const auto bit_index : element_positions) {
                combined = crypto.add(
                    combined, encrypted_filters[party].at(bit_index));
            }
        }
        if (crypto.decrypt_is_zero(combined)) {
            candidates.push_back(element);
        }
    }
    party_times[0] = elapsed_microseconds(designated_start, Clock::now());
    const auto wall_end = Clock::now();

    std::uint64_t total_computation = 0;
    for (const auto party_time : party_times) {
        total_computation += party_time;
    }

    const auto other_parties = inputs.size() - 1;
    const auto item_count = inputs.front().size();
    const auto request_bytes =
        checked_product(other_parties, parameters.bit_count, simulated_ciphertext_bytes);
    const auto response_bytes =
        checked_product(other_parties, item_count, simulated_ciphertext_bytes);
    const auto share_bytes =
        checked_product(other_parties, item_count, simulated_share_bytes);

    if (request_bytes > std::numeric_limits<std::uint64_t>::max() - response_bytes ||
        request_bytes + response_bytes >
            std::numeric_limits<std::uint64_t>::max() - share_bytes) {
        throw std::overflow_error("Total communication estimate overflow");
    }

    return {
        std::move(candidates),
        std::move(party_times),
        parameters.bit_count,
        parameters.hash_count,
        total_computation,
        elapsed_microseconds(wall_start, wall_end),
        request_bytes,
        response_bytes,
        share_bytes,
        request_bytes + response_bytes + share_bytes
    };
}

Inputs make_test_inputs(
    std::size_t party_count,
    std::size_t set_size,
    std::size_t intersection_size) {
    if (party_count < 2) {
        throw std::invalid_argument("At least two parties are required");
    }
    if (set_size == 0 || intersection_size > set_size) {
        throw std::invalid_argument(
            "Set size must be positive and intersection size cannot exceed it");
    }

    Inputs inputs(party_count);
    for (std::size_t party = 0; party < party_count; ++party) {
        auto& input = inputs[party];
        input.reserve(set_size);
        for (std::size_t item = 0; item < intersection_size; ++item) {
            input.push_back("shared-" + std::to_string(item));
        }
        for (std::size_t item = intersection_size; item < set_size; ++item) {
            input.push_back(
                "party-" + std::to_string(party) + "-item-" + std::to_string(item));
        }
    }
    return inputs;
}

} // namespace pqmpsi
