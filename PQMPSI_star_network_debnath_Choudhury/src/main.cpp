#include "protocol/pq_mpsi.hpp"

#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Options {
    std::size_t parties = 3;
    std::size_t set_size = 1000;
    std::size_t intersection_size = 100;
    double false_positive_rate = 0.01;
    std::size_t runs = 1;
    std::filesystem::path output = "results/raw/benchmark.csv";
};

std::size_t parse_size(const std::string& value, const std::string& name) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument("Invalid value for " + name + ": " + value);
    }
    std::size_t consumed = 0;
    const auto parsed = std::stoull(value, &consumed);
    if (consumed != value.size()) {
        throw std::invalid_argument("Invalid value for " + name + ": " + value);
    }
    return static_cast<std::size_t>(parsed);
}

Options parse_options(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help") {
            std::cout
                << "Usage: pqmpsi_benchmark [options]\n"
                << "  --parties N                 Number of parties (default 3)\n"
                << "  --set-size N                Elements per party (default 1000)\n"
                << "  --intersection-size N       Shared elements (default 100)\n"
                << "  --false-positive-rate P     Per-filter Bloom rate (default 0.01)\n"
                << "  --runs N                    Repetitions (default 1)\n"
                << "  --output PATH               Append CSV results to PATH\n";
            std::exit(0);
        }
        if (i + 1 >= argc) {
            throw std::invalid_argument("Missing value for " + argument);
        }
        const std::string value = argv[++i];
        if (argument == "--parties") {
            options.parties = parse_size(value, argument);
        } else if (argument == "--set-size") {
            options.set_size = parse_size(value, argument);
        } else if (argument == "--intersection-size") {
            options.intersection_size = parse_size(value, argument);
        } else if (argument == "--false-positive-rate") {
            options.false_positive_rate = std::stod(value);
        } else if (argument == "--runs") {
            options.runs = parse_size(value, argument);
        } else if (argument == "--output") {
            options.output = value;
        } else {
            throw std::invalid_argument("Unknown option: " + argument);
        }
    }
    if (options.runs == 0) {
        throw std::invalid_argument("--runs must be positive");
    }
    if (options.parties < 2) {
        throw std::invalid_argument("--parties must be at least 2");
    }
    if (options.set_size == 0 || options.intersection_size > options.set_size) {
        throw std::invalid_argument(
            "--set-size must be positive and --intersection-size cannot exceed it");
    }
    return options;
}

bool is_empty_file(const std::filesystem::path& path) {
    return !std::filesystem::exists(path) || std::filesystem::file_size(path) == 0;
}

void write_row(
    std::ostream& output,
    std::size_t run,
    const Options& options,
    const pqmpsi::ProtocolResult& result) {
    output << run << ',' << options.parties << ',' << options.set_size << ','
           << options.intersection_size << ',' << result.bloom_bits_per_party << ','
           << result.bloom_hash_count << ',' << std::setprecision(8)
           << options.false_positive_rate << ',' << result.intersection_candidates.size()
           << ',' << (result.intersection_candidates.size() > options.intersection_size
                          ? result.intersection_candidates.size() -
                                options.intersection_size
                          : 0)
           << ',' << result.total_computation_microseconds << ','
           << result.wall_microseconds << ',' << result.request_bytes << ','
           << result.response_bytes << ',' << result.decryption_share_bytes << ','
           << result.estimated_total_communication_bytes << ",\"";
    for (std::size_t party = 0;
         party < result.party_computation_microseconds.size();
         ++party) {
        if (party != 0) {
            output << ';';
        }
        output << party << ':' << result.party_computation_microseconds[party];
    }
    output << "\"\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        const auto options = parse_options(argc, argv);
        if (!options.output.parent_path().empty()) {
            std::filesystem::create_directories(options.output.parent_path());
        }
        const bool write_header = is_empty_file(options.output);
        std::ofstream output(options.output, std::ios::app);
        if (!output) {
            throw std::runtime_error("Unable to open output CSV: " + options.output.string());
        }
        if (write_header) {
            output << "run,parties,set_size,configured_intersection_size,"
                      "bloom_bits_per_party,bloom_hash_count,false_positive_rate,"
                      "result_size,false_positive_candidates,total_computation_us,"
                      "wall_us,request_bytes,"
                      "response_bytes,decryption_share_bytes,total_estimated_bytes,"
                      "party_computation_us\n";
        }

        const auto inputs = pqmpsi::make_test_inputs(
            options.parties, options.set_size, options.intersection_size);
        for (std::size_t run = 1; run <= options.runs; ++run) {
            const auto result = pqmpsi::run_protocol_simulation(
                inputs, options.false_positive_rate);
            write_row(output, run, options, result);
            std::cout << "Run " << run << ": result size "
                      << result.intersection_candidates.size() << ", estimated "
                      << result.estimated_total_communication_bytes << " bytes\n";
        }
        if (!output) {
            throw std::runtime_error("Failed while writing benchmark results");
        }
        std::cout << "Results appended to " << options.output.string() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
