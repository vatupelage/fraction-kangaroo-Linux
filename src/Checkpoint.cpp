#include "Checkpoint.h"
#include "Utils.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <openssl/sha.h>
#include <iomanip>

void Checkpoint::Save(const std::string& filename, const CheckpointData& data) {
    Secp256k1 curve;

    // Write to temp file first for atomic operation
    std::string temp_filename = filename + ".temp";
    std::ofstream file(temp_filename);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot create checkpoint file: " + temp_filename);
    }

    // Write position
    file << data.current_position.GetHex() << std::endl;

    // Write current pubkey (compressed)
    file << curve.SerializePublicKey(data.current_pubkey, true) << std::endl;

    // Write current fraction (compressed)
    file << curve.SerializePublicKey(data.current_fraction, true) << std::endl;

    // Write config fingerprint
    file << data.config_fingerprint << std::endl;

    file.close();

    // Atomic rename
    if (std::rename(temp_filename.c_str(), filename.c_str()) != 0) {
        throw std::runtime_error("Failed to rename checkpoint file");
    }
}

CheckpointData Checkpoint::Load(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot open recovery file: " + filename);
    }

    CheckpointData data;
    Secp256k1 curve;

    std::string line;

    // Read position
    if (!std::getline(file, line) || line.empty()) {
        throw std::runtime_error("Invalid recovery file: missing position");
    }
    data.current_position.SetHex(line);

    // Read current pubkey
    if (!std::getline(file, line) || line.empty()) {
        throw std::runtime_error("Invalid recovery file: missing pubkey");
    }
    data.current_pubkey = curve.ParsePublicKey(line);

    // Read current fraction
    if (!std::getline(file, line) || line.empty()) {
        throw std::runtime_error("Invalid recovery file: missing fraction");
    }
    data.current_fraction = curve.ParsePublicKey(line);

    // Read config fingerprint
    if (!std::getline(file, line) || line.empty()) {
        throw std::runtime_error("Invalid recovery file: missing fingerprint");
    }
    data.config_fingerprint = line;

    file.close();

    return data;
}

std::string Checkpoint::ComputeFingerprint(const std::string& range_start,
                                          const std::string& range_end,
                                          const std::string& pubkey,
                                          int divisor_bits) {
    std::string combined = range_start + range_end + pubkey + std::to_string(divisor_bits);

    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char*>(combined.c_str()),
         combined.length(), hash);

    std::ostringstream oss;
    for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        oss << std::hex << std::setfill('0') << std::setw(2)
            << static_cast<int>(hash[i]);
    }

    return oss.str();
}
