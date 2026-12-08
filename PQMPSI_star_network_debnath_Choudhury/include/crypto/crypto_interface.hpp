#pragma once

#include <cstdint>

namespace pqmpsi {

// Transparent arithmetic used only to model ciphertext aggregation in benchmarks.
// This type provides no secrecy, authentication, or post-quantum security.
struct SimulatedCiphertext {
    std::uint64_t value;
};

class SimulationCrypto {
public:
    SimulatedCiphertext encrypt_bit(bool bit) const noexcept {
        return {bit ? 1U : 0U};
    }

    SimulatedCiphertext add(
        SimulatedCiphertext left,
        SimulatedCiphertext right) const noexcept {
        return {left.value + right.value};
    }

    bool decrypt_is_zero(SimulatedCiphertext ciphertext) const noexcept {
        return ciphertext.value == 0;
    }
};

} // namespace pqmpsi
