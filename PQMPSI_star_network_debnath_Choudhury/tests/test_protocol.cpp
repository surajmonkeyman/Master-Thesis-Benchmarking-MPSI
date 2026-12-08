#include "protocol/bloom_filter.hpp"
#include "protocol/pq_mpsi.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

int main() {
    using namespace pqmpsi;

    BloomFilter filter(1, 1);
    require(!filter.possibly_contains("uninserted"), "empty filter returned a match");
    filter.add("inserted");
    require(filter.possibly_contains("inserted"), "inserted value was not found");
    require(filter.possibly_contains("also-a-false-positive"),
            "expected one-bit filter false positive");

    const auto inputs = make_test_inputs(4, 20, 5);
    const auto result = run_protocol_simulation(inputs, 1e-9);
    require(result.intersection_candidates.size() == 5,
            "unexpected intersection candidate count");
    for (std::size_t i = 0; i < 5; ++i) {
        require(std::find(
                    result.intersection_candidates.begin(),
                    result.intersection_candidates.end(),
                    "shared-" + std::to_string(i)) !=
                    result.intersection_candidates.end(),
                "shared item missing from result");
    }
    require(result.party_computation_microseconds.size() == 4,
            "party timing count mismatch");
    require(result.bloom_bits_per_party > 0, "Bloom filter has no bits");
    require(result.bloom_hash_count > 0, "Bloom filter has no hash functions");
    require(result.request_bytes > 0, "request estimate is zero");
    require(result.response_bytes > 0, "response estimate is zero");
    require(result.decryption_share_bytes > 0, "share estimate is zero");
    require(result.estimated_total_communication_bytes ==
                result.request_bytes + result.response_bytes +
                    result.decryption_share_bytes,
            "total communication estimate mismatch");

    bool invalid_rate_rejected = false;
    try {
        (void)run_protocol_simulation(inputs, 1.0);
    } catch (const std::invalid_argument&) {
        invalid_rate_rejected = true;
    }
    require(invalid_rate_rejected, "invalid Bloom false-positive rate was accepted");

    bool invalid_party_count_rejected = false;
    try {
        (void)make_test_inputs(1, 10, 0);
    } catch (const std::invalid_argument&) {
        invalid_party_count_rejected = true;
    }
    require(invalid_party_count_rejected, "single-party input was accepted");
    return 0;
}
