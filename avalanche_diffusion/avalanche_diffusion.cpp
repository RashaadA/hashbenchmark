// Avalanche and diffusion experiment for SHA-256, SHA3-256, BLAKE3 and Cayley Hash.
// This is a separate executable; the original benchmark and Cayley code are unchanged.
// Compile alongside the existing Cayley implementation and BLAKE3 sources.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include "blake3.h"
#include <cayleyhash.h>

using Message = std::vector<std::uint8_t>;
constexpr std::size_t DIGEST_BYTES = 32; // Verified: Cayley matrixToBytes writes four 8-byte entries, big-endian.
constexpr std::size_t DIGEST_BITS = DIGEST_BYTES * 8;
using Digest = std::array<std::uint8_t, DIGEST_BYTES>;

struct RunConfig {
    std::string name;
    std::size_t messageCount;
    std::size_t messageBytes;
    std::uint64_t seed;
};

struct Results {
    std::vector<std::uint64_t> histogram;
    std::vector<std::uint64_t> distanceSum;
    std::vector<std::uint64_t> trialCount;
    std::vector<std::uint64_t> changedCount; // Flattened [inputBit * DIGEST_BITS + outputBit].
    std::uint64_t totalDistance = 0;
    std::uint64_t totalTrials = 0;
};

// Hash input using one of the four existing implementations and return 32 raw digest bytes.
Digest hashMessage(const std::string& algorithm, const Message& message) {
    Digest digest{};
    if (algorithm == "SHA-256") {
        if (!SHA256(message.data(), message.size(), digest.data()))
            throw std::runtime_error("SHA-256 failed");
    }
    else if (algorithm == "SHA3-256") {
        EVP_MD_CTX* context = EVP_MD_CTX_new();
        if (!context) throw std::runtime_error("Cannot allocate SHA3 context");
        unsigned int outputLength = 0;
        const bool ok = EVP_DigestInit_ex(context, EVP_sha3_256(), nullptr) == 1 &&
            EVP_DigestUpdate(context, message.data(), message.size()) == 1 &&
            EVP_DigestFinal_ex(context, digest.data(), &outputLength) == 1;
        EVP_MD_CTX_free(context);
        if (!ok || outputLength != DIGEST_BYTES)
            throw std::runtime_error("SHA3-256 failed or returned unexpected digest length");
    }
    else if (algorithm == "BLAKE3") {
        blake3_hasher hasher;
        blake3_hasher_init(&hasher);
        blake3_hasher_update(&hasher, message.data(), message.size());
        blake3_hasher_finalize(&hasher, digest.data(), DIGEST_BYTES);
    }
    else if (algorithm == "Cayley hash") {
        cayleyHash(message.data(), message.size(), digest.data());
    }
    else {
        throw std::invalid_argument("Unknown hash algorithm: " + algorithm);
    }
    return digest;
}

// Generate the base messages once per run, using the guide's generator and low-byte rule.
std::vector<Message> makeMessages(const RunConfig& config) {
    std::mt19937_64 rng(config.seed);
    std::vector<Message> messages(config.messageCount, Message(config.messageBytes));
    for (auto& message : messages)
        for (auto& byte : message)
            byte = static_cast<std::uint8_t>(rng() & 0xFFULL);
    return messages;
}

// Return a fresh message with exactly one MSB-first input bit flipped.
Message flipOneBit(const Message& original, std::size_t bitIndex) {
    if (bitIndex >= original.size() * 8)
        throw std::out_of_range("Input bit index is out of range");
    Message modified = original;
    modified[bitIndex / 8] ^= static_cast<std::uint8_t>(1u << (7u - (bitIndex % 8)));
    return modified;
}

// Return whether a specified MSB-first bit in a raw byte buffer is set.
bool bitIsSet(const std::uint8_t* bytes, std::size_t bitIndex) {
    return (bytes[bitIndex / 8] & (1u << (7u - (bitIndex % 8)))) != 0;
}

// Calculate the Hamming distance between two raw digests, for pilot self-tests.
std::size_t hammingDistance(const Digest& a, const Digest& b) {
    std::size_t distance = 0;
    for (std::size_t j = 0; j < DIGEST_BITS; ++j)
        distance += bitIsSet(a.data(), j) != bitIsSet(b.data(), j);
    return distance;
}

// Check XOR counting, MSB-first indexing, and the single-bit flip invariant.
void selfTest() {
    Digest zero{}, ones{};
    ones.fill(0xFF);
    if (hammingDistance(zero, zero) != 0 || hammingDistance(zero, ones) != DIGEST_BITS)
        throw std::runtime_error("Digest XOR self-test failed");
    const Message original{ 0x96, 0x6C };
    const Message flipped = flipOneBit(original, 3);
    if (flipped != Message({ 0x86, 0x6C }))
        throw std::runtime_error("Input flip self-test failed");
    // A one-byte identity toy hash has an 8x8 diagonal influence matrix.
    std::array<std::array<unsigned, 8>, 8> toy{};
    for (std::size_t i = 0; i < 8; ++i) {
        const Message changed = flipOneBit(Message{ 0x96 }, i);
        const std::uint8_t difference = static_cast<std::uint8_t>(0x96 ^ changed[0]);
        for (std::size_t j = 0; j < 8; ++j)
            toy[i][j] += bitIsSet(&difference, j) ? 1u : 0u;
    }
    for (std::size_t i = 0; i < 8; ++i)
        for (std::size_t j = 0; j < 8; ++j)
            if (toy[i][j] != static_cast<unsigned>(i == j))
                throw std::runtime_error("Toy diffusion matrix self-test failed");
}

// Collect avalanche and diffusion measurements in the same comparison loop.
Results measure(const std::string& algorithm, const std::vector<Message>& messages,
    std::size_t messageBytes) {
    const std::size_t inputBits = messageBytes * 8;
    Results result;
    result.histogram.assign(DIGEST_BITS + 1, 0);
    result.distanceSum.assign(inputBits, 0);
    result.trialCount.assign(inputBits, 0);
    result.changedCount.assign(inputBits * DIGEST_BITS, 0);
    for (const Message& original : messages) {
        if (original.size() != messageBytes)
            throw std::runtime_error("Unexpected base message length");
        const Digest baseline = hashMessage(algorithm, original);
        for (std::size_t i = 0; i < inputBits; ++i) {
            const Message modified = flipOneBit(original, i);
            const Digest changed = hashMessage(algorithm, modified);
            std::size_t distance = 0;
            for (std::size_t j = 0; j < DIGEST_BITS; ++j) {
                if (bitIsSet(baseline.data(), j) != bitIsSet(changed.data(), j)) {
                    ++result.changedCount[i * DIGEST_BITS + j];
                    ++distance;
                }
            }
            ++result.histogram[distance];
            result.distanceSum[i] += distance;
            ++result.trialCount[i];
            result.totalDistance += distance;
            ++result.totalTrials;
        }
    }
    return result;
}

// Verify trial totals and agreement between avalanche row means and diffusion row sums.
void verifyResults(const Results& result, std::size_t messageCount, std::size_t inputBits) {
    const std::uint64_t expected = static_cast<std::uint64_t>(messageCount) * inputBits;
    std::uint64_t histogramTotal = 0;
    std::uint64_t histogramDistance = 0;
    for (std::size_t d = 0; d < result.histogram.size(); ++d) {
        histogramTotal += result.histogram[d];
        histogramDistance += d * result.histogram[d];
    }
    if (result.totalTrials != expected || histogramTotal != expected ||
        histogramDistance != result.totalDistance)
        throw std::runtime_error("Avalanche totals do not match");
    for (std::size_t i = 0; i < inputBits; ++i) {
        if (result.trialCount[i] != messageCount)
            throw std::runtime_error("Unexpected trials per input bit");
        std::uint64_t diffusionSum = 0;
        for (std::size_t j = 0; j < DIGEST_BITS; ++j)
            diffusionSum += result.changedCount[i * DIGEST_BITS + j];
        if (diffusionSum != result.distanceSum[i])
            throw std::runtime_error("Diffusion and avalanche row sums disagree");
    }
}

// Calculate sample standard deviation from the complete distance histogram.
double sampleStdDev(const Results& result) {
    if (result.totalTrials < 2) return 0.0;
    const double mean = static_cast<double>(result.totalDistance) / result.totalTrials;
    double squaredDeviations = 0.0;
    for (std::size_t d = 0; d < result.histogram.size(); ++d) {
        const double difference = static_cast<double>(d) - mean;
        squaredDeviations += static_cast<double>(result.histogram[d]) * difference * difference;
    }
    return std::sqrt(squaredDeviations / (result.totalTrials - 1));
}

// Append all required raw counts and percentages to the guide's four CSV files.
void saveResults(const std::string& runId, const std::string& algorithm,
    const RunConfig& config, const std::string& revision,
    std::uint64_t cayleyPrime, const Results& result,
    std::ofstream& runs, std::ofstream& histogram,
    std::ofstream& byBit, std::ofstream& diffusion) {
    const std::size_t inputBits = config.messageBytes * 8;
    runs << runId << ',' << algorithm << ',' << config.messageBytes << ',' << DIGEST_BITS
        << ',' << config.messageCount << ',' << config.seed << ',' << revision << ',';
    if (algorithm == "Cayley hash") runs << cayleyPrime;
    runs << '\n';
    for (std::size_t d = 0; d <= DIGEST_BITS; ++d)
        histogram << runId << ',' << d << ',' << result.histogram[d] << '\n';
    for (std::size_t i = 0; i < inputBits; ++i) {
        const double mean = static_cast<double>(result.distanceSum[i]) / result.trialCount[i];
        byBit << runId << ',' << i << ',' << result.trialCount[i] << ','
            << result.distanceSum[i] << ',' << mean << ','
            << (100.0 * mean / DIGEST_BITS) << '\n';
        for (std::size_t j = 0; j < DIGEST_BITS; ++j) {
            const std::uint64_t count = result.changedCount[i * DIGEST_BITS + j];
            diffusion << runId << ',' << i << ',' << j << ',' << result.trialCount[i]
                << ',' << count << ','
                << (static_cast<double>(count) / result.trialCount[i]) << '\n';
        }
    }
}

// Print avalanche mean/spread and diffusion deviations for a single algorithm and run.
void printSummary(const std::string& algorithm, const Results& result,
    std::size_t inputBits) {
    const double mean = static_cast<double>(result.totalDistance) / result.totalTrials;
    double sumDeviation = 0.0;
    double maximumDeviation = -1.0;
    std::size_t maxInput = 0, maxOutput = 0;
    for (std::size_t i = 0; i < inputBits; ++i)
        for (std::size_t j = 0; j < DIGEST_BITS; ++j) {
            const double rate = static_cast<double>(result.changedCount[i * DIGEST_BITS + j]) /
                result.trialCount[i];
            const double deviation = std::abs(rate - 0.5);
            sumDeviation += deviation;
            if (deviation > maximumDeviation) {
                maximumDeviation = deviation;
                maxInput = i;
                maxOutput = j;
            }
        }
    std::cout << algorithm << ": mean=" << mean << " bits ("
        << (100.0 * mean / DIGEST_BITS) << "%), sample SD=" << sampleStdDev(result)
        << ", mean |rate-0.5|=" << (sumDeviation / (inputBits * DIGEST_BITS))
        << ", max |rate-0.5|=" << maximumDeviation
        << " at input " << maxInput << ", output " << maxOutput << '\n';
}

// Open an output CSV, verify success, and write its column headers.
void openCsv(std::ofstream& file, const std::string& name, const std::string& header) {
    file.open(name, std::ios::trunc);
    if (!file) throw std::runtime_error("Could not create " + name);
    file << header << '\n';
}

// Select pilot, main, or all; run each configuration separately with shared messages.
int main(int argc, char* argv[]) {
    try {
        if (argc < 2 || argc > 3) {
            std::cerr << "Usage: " << argv[0] << " pilot|main|all [code_revision]\n";
            return 1;
        }
        const std::string mode = argv[1];
        if (mode != "pilot" && mode != "main" && mode != "all") {
            std::cerr << "Mode must be pilot, main, or all\n";
            return 1;
        }
        const std::string revision = argc == 3 ? argv[2] : "unspecified";
        if (revision.find(',') != std::string::npos || revision.find('\n') != std::string::npos)
            throw std::invalid_argument("Code revision cannot contain commas or newlines");
        selfTest();
        // Initialize the Cayley prime exactly once before its cached transition table is built.
        initializeCayleyHashModulus();
        const std::uint64_t prime = getCayleyHashModulus();
        const std::vector<RunConfig> configs = {
            { "pilot", 20, 16, 2026ULL },
            { "main_a", 1000, 16, 123456789ULL },
            { "main_b", 1000, 64, 123456790ULL }
        };
        const std::vector<std::string> algorithms = {
            "SHA-256", "SHA3-256", "BLAKE3", "Cayley hash"
        };
        std::ofstream runs, histogram, byBit, diffusion;
        openCsv(runs, "runs.csv", "run_id,algorithm,message_bytes,digest_bits,base_message_count,seed,code_revision,cayley_prime");
        openCsv(histogram, "avalanche_histogram.csv", "run_id,distance_bits,trial_count");
        openCsv(byBit, "avalanche_by_bit.csv", "run_id,input_bit,trial_count,distance_sum,mean_distance,mean_percent_changed");
        openCsv(diffusion, "diffusion.csv", "run_id,input_bit,output_bit,trial_count,changed_count,change_rate");
        runs << std::setprecision(12);
        histogram << std::setprecision(12);
        byBit << std::setprecision(12);
        diffusion << std::setprecision(12);
        for (const RunConfig& config : configs) {
            if ((mode == "pilot" && config.name != "pilot") ||
                (mode == "main" && config.name == "pilot")) continue;
            // The same message collection is reused unchanged for every algorithm.
            const std::vector<Message> messages = makeMessages(config);
            std::cout << "\nRun " << config.name << ": " << config.messageCount
                << " messages x " << config.messageBytes << " bytes, seed "
                << config.seed << '\n';
            for (const std::string& algorithm : algorithms) {
                const std::string runId = config.name + "_" +
                    (algorithm == "SHA-256" ? "sha256" :
                        algorithm == "SHA3-256" ? "sha3_256" :
                        algorithm == "BLAKE3" ? "blake3" : "cayley") +
                    "_" + std::to_string(config.seed);
                const Results result = measure(algorithm, messages, config.messageBytes);
                verifyResults(result, config.messageCount, config.messageBytes * 8);
                saveResults(runId, algorithm, config, revision, prime, result,
                    runs, histogram, byBit, diffusion);
                printSummary(algorithm, result, config.messageBytes * 8);
            }
        }
        if (!runs || !histogram || !byBit || !diffusion)
            throw std::runtime_error("Writing one or more CSV files failed");
        std::cout << "\nSaved runs.csv, avalanche_histogram.csv, "
            << "avalanche_by_bit.csv, diffusion.csv\n";
        std::cout << "Cayley prime: " << prime << "\n"
            << "Digest format: 32 raw bytes; Cayley matrix entries a,b,c,d, "
            << "each 64-bit big-endian.\n"
            << "Generator: mt19937_64, low 8 bits of each draw, sequential message order.\n";
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
