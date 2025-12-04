#ifndef CHECKPOINT_H
#define CHECKPOINT_H

#include "BigInt256.h"
#include "Secp256k1.h"
#include <string>

struct CheckpointData {
    BigInt256 current_position;
    std::string config_fingerprint;

    // Note: We only save position. All other state (divided_pubkey, fraction_point, etc.)
    // is recomputed from the configuration on load, ensuring consistency.
};

class Checkpoint {
public:
    static void Save(const std::string& filename, const CheckpointData& data);
    static CheckpointData Load(const std::string& filename);
    static std::string ComputeFingerprint(const std::string& range_start,
                                         const std::string& range_end,
                                         const std::string& pubkey,
                                         int divisor_bits);
};

#endif // CHECKPOINT_H
