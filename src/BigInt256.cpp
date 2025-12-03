#include "BigInt256.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <stdexcept>
#include <gmp.h>

// Secp256k1 curve order N
static const char* SECP256K1_N_HEX = "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141";

BigInt256::BigInt256() {
    SetZero();
}

BigInt256::BigInt256(uint64_t value) {
    SetZero();
    // Store in big-endian: most significant bytes first
    bytes[24] = (value >> 56) & 0xFF;
    bytes[25] = (value >> 48) & 0xFF;
    bytes[26] = (value >> 40) & 0xFF;
    bytes[27] = (value >> 32) & 0xFF;
    bytes[28] = (value >> 24) & 0xFF;
    bytes[29] = (value >> 16) & 0xFF;
    bytes[30] = (value >> 8) & 0xFF;
    bytes[31] = value & 0xFF;
}

BigInt256::BigInt256(const std::string& hex) {
    SetHex(hex);
}

BigInt256 BigInt256::FromHex(const std::string& hex) {
    return BigInt256(hex);
}

BigInt256 BigInt256::Zero() {
    return BigInt256();
}

BigInt256 BigInt256::One() {
    return BigInt256(1);
}

void BigInt256::SetZero() {
    bytes.fill(0);
}

void BigInt256::SetOne() {
    bytes.fill(0);
    bytes[31] = 1;
}

void BigInt256::SetHex(const std::string& hex) {
    SetZero();

    std::string clean_hex = hex;
    if (clean_hex.substr(0, 2) == "0x" || clean_hex.substr(0, 2) == "0X") {
        clean_hex = clean_hex.substr(2);
    }

    // Pad to 64 characters (256 bits = 32 bytes)
    while (clean_hex.length() < 64) {
        clean_hex = "0" + clean_hex;
    }

    if (clean_hex.length() > 64) {
        throw std::invalid_argument("Hex string too long for 256-bit integer");
    }

    // Convert hex string to bytes (big-endian)
    for (size_t i = 0; i < 32; i++) {
        std::string byte_str = clean_hex.substr(i * 2, 2);
        bytes[i] = static_cast<uint8_t>(std::stoul(byte_str, nullptr, 16));
    }
}

std::string BigInt256::GetHex() const {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');

    for (size_t i = 0; i < 32; i++) {
        oss << std::setw(2) << static_cast<int>(bytes[i]);
    }

    return oss.str();
}

bool BigInt256::IsZero() const {
    for (const auto& byte : bytes) {
        if (byte != 0) return false;
    }
    return true;
}

bool BigInt256::IsNonZero() const {
    return !IsZero();
}

int BigInt256::Compare(const BigInt256& other) const {
    // Compare in big-endian order (most significant byte first)
    for (size_t i = 0; i < 32; i++) {
        if (bytes[i] < other.bytes[i]) return -1;
        if (bytes[i] > other.bytes[i]) return 1;
    }
    return 0;
}

bool BigInt256::operator==(const BigInt256& other) const {
    return bytes == other.bytes;
}

bool BigInt256::operator!=(const BigInt256& other) const {
    return bytes != other.bytes;
}

bool BigInt256::operator<(const BigInt256& other) const {
    return Compare(other) < 0;
}

bool BigInt256::operator>(const BigInt256& other) const {
    return Compare(other) > 0;
}

bool BigInt256::operator<=(const BigInt256& other) const {
    return Compare(other) <= 0;
}

bool BigInt256::operator>=(const BigInt256& other) const {
    return Compare(other) >= 0;
}

bool BigInt256::TestBit(int bit) const {
    if (bit < 0 || bit >= 256) return false;
    // In big-endian: bit 0 is the LSB (rightmost bit in bytes[31])
    int byte_idx = 31 - (bit / 8);
    int bit_idx = bit % 8;
    return (bytes[byte_idx] & (1 << bit_idx)) != 0;
}

void BigInt256::SetBit(int bit) {
    if (bit < 0 || bit >= 256) return;
    int byte_idx = 31 - (bit / 8);
    int bit_idx = bit % 8;
    bytes[byte_idx] |= (1 << bit_idx);
}

void BigInt256::ClearBit(int bit) {
    if (bit < 0 || bit >= 256) return;
    int byte_idx = 31 - (bit / 8);
    int bit_idx = bit % 8;
    bytes[byte_idx] &= ~(1 << bit_idx);
}

void BigInt256::ShiftRight() {
    // Shift right by 1 bit (big-endian)
    uint8_t carry = 0;
    for (int i = 0; i < 32; i++) {
        uint8_t next_carry = (bytes[i] & 1) << 7;
        bytes[i] = (bytes[i] >> 1) | carry;
        carry = next_carry;
    }
}

void BigInt256::ShiftLeft() {
    // Shift left by 1 bit (big-endian)
    uint8_t carry = 0;
    for (int i = 31; i >= 0; i--) {
        uint8_t next_carry = (bytes[i] & 0x80) >> 7;
        bytes[i] = (bytes[i] << 1) | carry;
        carry = next_carry;
    }
}

bool BigInt256::Add(const BigInt256& a, const BigInt256& b) {
    uint16_t carry = 0;
    // Add in big-endian order (start from least significant byte)
    for (int i = 31; i >= 0; i--) {
        uint16_t sum = static_cast<uint16_t>(a.bytes[i]) +
                       static_cast<uint16_t>(b.bytes[i]) + carry;
        bytes[i] = static_cast<uint8_t>(sum & 0xFF);
        carry = sum >> 8;
    }
    return carry != 0;
}

bool BigInt256::Sub(const BigInt256& a, const BigInt256& b) {
    uint16_t borrow = 0;
    // Subtract in big-endian order (start from least significant byte)
    for (int i = 31; i >= 0; i--) {
        int16_t diff = static_cast<int16_t>(a.bytes[i]) -
                       static_cast<int16_t>(b.bytes[i]) - borrow;
        if (diff < 0) {
            diff += 256;
            borrow = 1;
        } else {
            borrow = 0;
        }
        bytes[i] = static_cast<uint8_t>(diff);
    }
    return borrow != 0;
}

void BigInt256::Neg() {
    // Two's complement negation
    for (auto& byte : bytes) {
        byte = ~byte;
    }
    BigInt256 one(1);
    Add(*this, one);
}

// Helper function to get curve order N
const BigInt256& BigInt256::GetN() {
    static BigInt256 n(SECP256K1_N_HEX);
    return n;
}

// Modular arithmetic using GMP
void BigInt256::AddModN(const BigInt256& a, const BigInt256& b) {
    mpz_t ma, mb, mn, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mn);
    mpz_init(result);

    // Import from big-endian bytes
    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mb, 32, 1, 1, 1, 0, b.bytes.data());
    mpz_import(mn, 32, 1, 1, 1, 0, GetN().bytes.data());

    // Add and reduce modulo N
    mpz_add(result, ma, mb);
    mpz_mod(result, result, mn);

    // Export back to big-endian bytes
    size_t count = 0;
    SetZero();
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mb);
    mpz_clear(mn);
    mpz_clear(result);
}

void BigInt256::SubModN(const BigInt256& a, const BigInt256& b) {
    mpz_t ma, mb, mn, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mn);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mb, 32, 1, 1, 1, 0, b.bytes.data());
    mpz_import(mn, 32, 1, 1, 1, 0, GetN().bytes.data());

    mpz_sub(result, ma, mb);
    mpz_mod(result, result, mn);

    size_t count = 0;
    SetZero();
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mb);
    mpz_clear(mn);
    mpz_clear(result);
}

void BigInt256::MulModN(const BigInt256& a, const BigInt256& b) {
    mpz_t ma, mb, mn, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mn);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mb, 32, 1, 1, 1, 0, b.bytes.data());
    mpz_import(mn, 32, 1, 1, 1, 0, GetN().bytes.data());

    mpz_mul(result, ma, mb);
    mpz_mod(result, result, mn);

    size_t count = 0;
    SetZero();
    // Export and get the actual byte count
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        // Copy to the end of our buffer (big-endian, so small numbers go at the end)
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mb);
    mpz_clear(mn);
    mpz_clear(result);
}

void BigInt256::ModInvN(const BigInt256& a) {
    mpz_t ma, mn, result;
    mpz_init(ma);
    mpz_init(mn);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mn, 32, 1, 1, 1, 0, GetN().bytes.data());

    // Compute modular inverse
    if (mpz_invert(result, ma, mn) == 0) {
        mpz_clear(ma);
        mpz_clear(mn);
        mpz_clear(result);
        throw std::runtime_error("Modular inverse does not exist (value not coprime with N)");
    }

    size_t count;
    SetZero();
    mpz_export(bytes.data(), &count, 1, 1, 1, 0, result);

    mpz_clear(ma);
    mpz_clear(mn);
    mpz_clear(result);
}

// General modular arithmetic (for field operations mod P)
void BigInt256::AddMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod) {
    mpz_t ma, mb, mmod, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mmod);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mb, 32, 1, 1, 1, 0, b.bytes.data());
    mpz_import(mmod, 32, 1, 1, 1, 0, mod.bytes.data());

    mpz_add(result, ma, mb);
    mpz_mod(result, result, mmod);

    size_t count = 0;
    SetZero();
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mb);
    mpz_clear(mmod);
    mpz_clear(result);
}

void BigInt256::SubMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod) {
    mpz_t ma, mb, mmod, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mmod);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mb, 32, 1, 1, 1, 0, b.bytes.data());
    mpz_import(mmod, 32, 1, 1, 1, 0, mod.bytes.data());

    mpz_sub(result, ma, mb);
    mpz_mod(result, result, mmod);

    size_t count = 0;
    SetZero();
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mb);
    mpz_clear(mmod);
    mpz_clear(result);
}

void BigInt256::MulMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod) {
    mpz_t ma, mb, mmod, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mmod);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mb, 32, 1, 1, 1, 0, b.bytes.data());
    mpz_import(mmod, 32, 1, 1, 1, 0, mod.bytes.data());

    mpz_mul(result, ma, mb);
    mpz_mod(result, result, mmod);

    size_t count = 0;
    SetZero();
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mb);
    mpz_clear(mmod);
    mpz_clear(result);
}

void BigInt256::ModInv(const BigInt256& a, const BigInt256& mod) {
    mpz_t ma, mmod, result;
    mpz_init(ma);
    mpz_init(mmod);
    mpz_init(result);

    mpz_import(ma, 32, 1, 1, 1, 0, a.bytes.data());
    mpz_import(mmod, 32, 1, 1, 1, 0, mod.bytes.data());

    if (mpz_invert(result, ma, mmod) == 0) {
        mpz_clear(ma);
        mpz_clear(mmod);
        mpz_clear(result);
        throw std::runtime_error("Modular inverse does not exist");
    }

    size_t count = 0;
    SetZero();
    uint8_t* ptr = (uint8_t*)mpz_export(nullptr, &count, 1, 1, 1, 0, result);
    if (ptr && count > 0) {
        if (count <= 32) {
            memcpy(bytes.data() + (32 - count), ptr, count);
        }
        free(ptr);
    }

    mpz_clear(ma);
    mpz_clear(mmod);
    mpz_clear(result);
}
