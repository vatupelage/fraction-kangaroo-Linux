#include "FractionKangaroo.h"
#include "Utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <csignal>
#include <unistd.h>
#include <sys/wait.h>

static std::atomic<bool> g_signal_received{false};

static void SignalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        g_signal_received = true;
    }
}

FractionKangaroo::FractionKangaroo(const Config& config)
    : config_(config), start_time_(std::chrono::steady_clock::now()) {

    // Install signal handlers
    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    Initialize();
}

FractionKangaroo::~FractionKangaroo() {
    should_stop_ = true;
    if (checkpoint_thread_.joinable()) {
        checkpoint_thread_.join();
    }
}

void FractionKangaroo::Initialize() {
    std::cout << "FractionKangaroo Linux v1.0" << std::endl;
    std::cout << "===========================" << std::endl;

    // Parse range
    range_start_.SetHex(config_.range_start);
    range_end_.SetHex(config_.range_end);

    if (range_start_.IsZero()) {
        throw std::runtime_error("Range start cannot be zero");
    }

    if (range_end_ <= range_start_) {
        throw std::runtime_error("Range end must be greater than range start");
    }

    std::cout << "START RANGE= " << range_start_.GetHex() << std::endl;
    std::cout << "  END RANGE= " << range_end_.GetHex() << std::endl;

    // Save original range start before division
    original_range_start_ = range_start_;

    // Parse target public key
    target_pubkey_ = curve_.ParsePublicKey(config_.target_pubkey);

    // Compute divisor
    ComputeDivisor();

    // Divide range by divisor
    for (int i = 0; i < config_.divisor_bits; i++) {
        range_start_.ShiftRight();
        range_end_.ShiftRight();
    }

    std::cout << "DIV START RANGE= " << range_start_.GetHex() << std::endl;
    std::cout << "DIV   END RANGE= " << range_end_.GetHex() << std::endl;

    // Compute range width
    range_width_.Sub(range_end_, range_start_);

    // Count bits in range
    int bit_count = 0;
    BigInt256 temp = range_width_;
    while (temp.IsNonZero()) {
        temp.ShiftRight();
        bit_count++;
    }
    std::cout << "WIDTH RANGE= 2^" << bit_count << std::endl;

    // Compute fraction point = G / divisor
    ComputeFractionPoint();

    // Compute divided pubkey = target_pubkey / divisor
    divided_pubkey_ = curve_.Divide(target_pubkey_, divisor_);

    // Compute subtraction point
    ComputeSubtractionPoint();

    // Compute config fingerprint
    config_fingerprint_ = Checkpoint::ComputeFingerprint(
        config_.range_start, config_.range_end,
        config_.target_pubkey, config_.divisor_bits);

    std::cout << "Current config hash[" << config_fingerprint_ << "]" << std::endl;

    // Handle recovery or initial position
    if (config_.is_recovery) {
        InitializeFromCheckpoint();
    } else {
        current_position_.SetHex(config_.start_position);

        if (current_position_ >= divisor_) {
            throw std::runtime_error("Position is out of range");
        }
    }

    std::cout << "Save checkpoint every " << config_.checkpoint_interval << " seconds" << std::endl;
    std::cout << std::endl;

    // Start checkpoint thread
    StartCheckpointThread();
}

void FractionKangaroo::InitializeFromCheckpoint() {
    std::cout << "Loading recovery file: " << config_.recovery_file << std::endl;

    CheckpointData checkpoint = Checkpoint::Load(config_.recovery_file);

    if (checkpoint.config_fingerprint != config_fingerprint_) {
        throw std::runtime_error("Recovery file configuration does not match current configuration");
    }

    current_position_ = checkpoint.current_position;

    std::cout << "Recovered position: " << current_position_.GetHex() << std::endl;
}

void FractionKangaroo::ComputeDivisor() {
    divisor_.SetOne();
    for (int i = 0; i < config_.divisor_bits; i++) {
        divisor_.ShiftLeft();
    }
    std::cout << "Divisor 2^" << config_.divisor_bits << " = " << divisor_.GetHex() << std::endl;
}

void FractionKangaroo::ComputeFractionPoint() {
    // Fraction point = G / divisor
    fraction_point_ = curve_.Divide(curve_.G, divisor_);
    std::cout << "Fraction point X: " << fraction_point_.x.GetHex() << std::endl;
    std::cout << "Fraction point Y: " << fraction_point_.y.GetHex() << std::endl;
}

void FractionKangaroo::ComputeSubtractionPoint() {
    // Subtraction point = -(G * original_range_start)
    // This matches the Windows PureBasic code: PubkeyBIG = -(G * PrivBIG) where PrivBIG is the range start
    subtraction_point_ = curve_.Multiply(curve_.G, original_range_start_);
    subtraction_point_ = curve_.Negate(subtraction_point_);
}

void FractionKangaroo::Run() {
    bool found = false;

    while (!found && current_position_ < divisor_ && !g_signal_received && !should_stop_) {
        PrintProgress();

        if (RunKangarooAtPosition()) {
            found = true;
            break;
        }

        if (collision_detected_) {
            // Collision in solver output: skip result but still advance to next position
            collision_detected_ = false;
        }

        // Advance to next position (simple increment - all state recomputed in RunKangarooAtPosition)
        BigInt256 one(1);
        BigInt256 next_pos;
        next_pos.Add(current_position_, one);
        current_position_ = next_pos;
    }

    should_stop_ = true;
    if (checkpoint_thread_.joinable()) {
        checkpoint_thread_.join();
    }

    if (g_signal_received) {
        std::cout << "\nInterrupted by user. Saving checkpoint..." << std::endl;
        SaveCheckpointNow();
    }

    if (found) {
        std::cout << "\n*** SEARCH COMPLETED SUCCESSFULLY ***" << std::endl;
        std::cout << "Private key found and verified!" << std::endl;
    } else if (!found && current_position_ >= divisor_) {
        std::cout << "\nSearched all positions without finding key." << std::endl;
    }

    auto elapsed = std::chrono::steady_clock::now() - start_time_;
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(elapsed);
    std::cout << "Total time: " << Utils::FormatDuration(seconds) << std::endl;
}

bool FractionKangaroo::RunKangarooAtPosition() {
    // Recompute transformation for current position
    // Windows algorithm: shifted_pubkey = (P_target - G*position)/divisor - G*range_start
    //
    // Step 1: Compute fraction offset = (G/divisor) * position
    Point fraction_offset;
    if (current_position_.IsZero()) {
        // At position 0: no fraction offset (use infinity/identity)
        fraction_offset = Point();  // Infinity point
        fraction_offset.SetInfinity();
    } else {
        // At position p > 0: offset = fraction_point * p
        fraction_offset = curve_.Multiply(fraction_point_, current_position_);
    }

    // Step 2: Compute search_pubkey = divided_pubkey - fraction_offset
    //         where divided_pubkey = P_target / divisor (constant)
    Point search_pubkey;
    if (fraction_offset.IsInfinity()) {
        // P - infinity = P
        search_pubkey = divided_pubkey_;
    } else {
        Point neg_offset = curve_.Negate(fraction_offset);
        search_pubkey = curve_.Add(divided_pubkey_, neg_offset);
    }

    // Step 3: Compute shifted_pubkey = search_pubkey - G*range_start
    //         (subtraction_point_ = -(G * range_start))
    Point shifted_pubkey = curve_.Add(search_pubkey, subtraction_point_);

    std::cout << "SearchX  : " << search_pubkey.x.GetHex() << std::endl;
    std::cout << "ShiftedX : " << shifted_pubkey.x.GetHex() << std::endl;
    if (!fraction_offset.IsInfinity()) {
        std::cout << "FractionX: " << fraction_offset.x.GetHex() << std::endl;
    } else {
        std::cout << "FractionX: (infinity - position 0)" << std::endl;
    }

    // Create Kangaroo job file
    std::string job_file = "inkangaroo.txt";
    std::string output_file = "kangaroo_result.txt";

    // Delete previous result file
    if (Utils::FileExists(output_file)) {
        Utils::DeleteFile(output_file);
    }

    // Write job file
    std::ofstream job(job_file);
    if (!job.is_open()) {
        throw std::runtime_error("Cannot create Kangaroo job file");
    }

    BigInt256 zero;
    zero.SetZero();
    job << zero.GetHex() << std::endl;
    job << range_width_.GetHex() << std::endl;
    // JeanLuc's kangaroo expects uncompressed pubkeys like the original PureBasic version
    job << curve_.SerializePublicKey(shifted_pubkey, false) << std::endl;
    job.close();

    // Execute Kangaroo
    if (!ExecuteKangaroo(job_file, output_file)) {
        std::cout << "Kangaroo did not find key in this range" << std::endl;
        return false;
    }

    if (collision_detected_) {
        std::cout << "Kangaroo reported a collision; discarding this run." << std::endl;
        return false;
    }

    // Parse result
    BigInt256 kangaroo_solution;
    if (!ParseKangarooResult(output_file, kangaroo_solution)) {
        std::cout << "Failed to parse Kangaroo result" << std::endl;
        return false;
    }

    // Reconstruct full private key
    BigInt256 private_key = ReconstructPrivateKey(kangaroo_solution);

    // Verify
    if (VerifyPrivateKey(private_key)) {
        std::cout << "\n****************************" << std::endl;
        std::cout << "*** SOLUTION FOUND ***" << std::endl;
        std::cout << "KEY: 0x" << private_key.GetHex() << std::endl;
        Point result_pubkey = curve_.Multiply(curve_.G, private_key);
        std::cout << "PUB: " << curve_.SerializePublicKey(result_pubkey, true) << std::endl;
        std::cout << "****************************" << std::endl;

        // Write to win.txt
        std::ofstream win("win.txt", std::ios::app);
        if (win.is_open()) {
            win << "KEY: 0x" << private_key.GetHex() << std::endl;
            win << "PUB: " << curve_.SerializePublicKey(result_pubkey, true) << std::endl;
            win.close();
        }

        return true;
    } else {
        std::cout << "ERROR: Key verification failed!" << std::endl;
        std::cout << "Discarding unverified result and continuing search." << std::endl;
        return false;
    }
}

bool FractionKangaroo::ExecuteKangaroo(const std::string& job_file, const std::string& output_file) {
    // Build Kangaroo command
    std::ostringstream cmd;
    cmd << config_.kangaroo_path << " ";

    // Add DP parameter
    if (config_.dp_bits > 0) {
        cmd << "-d " << config_.dp_bits << " ";
    }

    // Add max operations
    cmd << "-m " << config_.max_operations_multiplier << " ";

    // Add user parameters
    if (!config_.kangaroo_params.empty()) {
        cmd << config_.kangaroo_params << " ";
    }

    // Add output file
    cmd << "-o " << output_file << " ";

    // Add job file
    cmd << job_file;

    // Capture solver stdout/stderr to inspect collisions
    std::string log_file = "kangaroo_stdout.txt";
    if (Utils::FileExists(log_file)) {
        Utils::DeleteFile(log_file);
    }
    cmd << " > " << log_file << " 2>&1";

    std::cout << "Running Kangaroo..." << std::endl;
    std::cout << "Command: " << cmd.str() << std::endl;

    // Execute Kangaroo
    int exit_code = std::system(cmd.str().c_str());

    std::cout << "Kangaroo finished with exit code: " << exit_code << std::endl;

    // Scan log for collision notice
    collision_detected_ = false;
    std::ifstream log(log_file);
    if (log.is_open()) {
        std::string line;
        while (std::getline(log, line)) {
            if (line.find("Collision detected") != std::string::npos) {
                collision_detected_ = true;
                std::cout << "Solver reported a collision. Halting further positions." << std::endl;
                break;
            }
        }
        log.close();
    }

    // Check if result file exists
    return Utils::FileExists(output_file);
}

bool FractionKangaroo::ParseKangarooResult(const std::string& output_file, BigInt256& solution) {
    std::ifstream file(output_file);
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    bool found_priv = false;

    // Look for line containing "Priv: 0x..."
    while (std::getline(file, line)) {
        size_t pos = line.find("Priv:");
        if (pos != std::string::npos) {
            // Extract hex value after "Priv:"
            size_t hex_start = line.find("0x", pos);
            if (hex_start != std::string::npos) {
                std::string hex_value = line.substr(hex_start + 2);
                // Remove any trailing whitespace
                hex_value.erase(hex_value.find_last_not_of(" \t\n\r") + 1);
                solution.SetHex(hex_value);
                found_priv = true;
                break;
            }
        }
    }

    file.close();
    return found_priv;
}

BigInt256 FractionKangaroo::ReconstructPrivateKey(const BigInt256& kangaroo_solution) {
    // Full key = (kangaroo_solution * divisor) + current_position + original_range_start
    // The subtraction of G*range_start in the pubkey transformation is compensated
    // by adding range_start back in the reconstruction.
    // All operations must be modulo N (curve order)

    BigInt256 scaled_result;
    scaled_result.MulModN(kangaroo_solution, divisor_);

    BigInt256 with_position;
    with_position.AddModN(scaled_result, current_position_);

    BigInt256 final_result;
    final_result.AddModN(with_position, original_range_start_);

    return final_result;
}

bool FractionKangaroo::VerifyPrivateKey(const BigInt256& privkey) {
    Point computed_pubkey = curve_.Multiply(curve_.G, privkey);
    return computed_pubkey.x == target_pubkey_.x && computed_pubkey.y == target_pubkey_.y;
}

void FractionKangaroo::StartCheckpointThread() {
    checkpoint_thread_ = std::thread([this]() {
        SaveCheckpointPeriodic();
    });
}

void FractionKangaroo::SaveCheckpointPeriodic() {
    auto last_save = std::chrono::steady_clock::now();

    while (!should_stop_) {
        std::this_thread::sleep_for(std::chrono::seconds(5));

        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_save);

        if (elapsed.count() >= config_.checkpoint_interval) {
            SaveCheckpointNow();
            last_save = now;
        }
    }
}

void FractionKangaroo::SaveCheckpointNow() {
    try {
        CheckpointData data;
        data.current_position = current_position_;
        data.config_fingerprint = config_fingerprint_;

        Checkpoint::Save("currentwork.txt", data);
        std::cout << "Checkpoint saved at position " << current_position_.GetHex() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Failed to save checkpoint: " << e.what() << std::endl;
    }
}

void FractionKangaroo::PrintProgress() {
    std::cout << "\n----------------------------------" << std::endl;
    std::cout << "Position : " << current_position_.GetHex() << std::endl;
}

std::string FractionKangaroo::FormatPosition() const {
    std::string hex = current_position_.GetHex();
    // Remove leading zeros
    size_t first_nonzero = hex.find_first_not_of('0');
    if (first_nonzero == std::string::npos) {
        return "0";
    }
    return hex.substr(first_nonzero);
}
