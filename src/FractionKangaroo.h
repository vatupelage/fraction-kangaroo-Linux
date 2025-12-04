#ifndef FRACTIONKANGAROO_H
#define FRACTIONKANGAROO_H

#include "BigInt256.h"
#include "Secp256k1.h"
#include "CommandLine.h"
#include "Checkpoint.h"
#include <string>
#include <chrono>
#include <atomic>
#include <thread>

class FractionKangaroo {
public:
    explicit FractionKangaroo(const Config& config);
    ~FractionKangaroo();

    void Run();

private:
    Config config_;
    Secp256k1 curve_;

    // Algorithm state
    BigInt256 original_range_start_;  // Original undivided range start
    BigInt256 range_start_;
    BigInt256 range_end_;
    BigInt256 range_width_;
    BigInt256 divisor_;
    Point target_pubkey_;
    Point divided_pubkey_;           // Immutable: P_target / divisor
    Point fraction_point_;           // Immutable: G / divisor
    Point subtraction_point_;        // Immutable: -(G * range_start)
    BigInt256 current_position_;

    // Checkpoint management
    std::atomic<bool> should_stop_{false};
    std::thread checkpoint_thread_;
    std::chrono::steady_clock::time_point start_time_;
    bool collision_detected_ = false;

    // Configuration fingerprint
    std::string config_fingerprint_;

    // Initialization
    void Initialize();
    void InitializeFromCheckpoint();
    void ComputeDivisor();
    void ComputeFractionPoint();
    void ComputeSubtractionPoint();

    // Main algorithm
    bool RunKangarooAtPosition();
    bool ExecuteKangaroo(const std::string& job_file, const std::string& output_file);
    bool ParseKangarooResult(const std::string& output_file, BigInt256& solution);
    BigInt256 ReconstructPrivateKey(const BigInt256& kangaroo_solution);
    bool VerifyPrivateKey(const BigInt256& privkey);

    // Checkpoint
    void StartCheckpointThread();
    void SaveCheckpointPeriodic();
    void SaveCheckpointNow();

    // Helpers
    void PrintInfo();
    void PrintProgress();
    std::string FormatPosition() const;
};

#endif // FRACTIONKANGAROO_H
