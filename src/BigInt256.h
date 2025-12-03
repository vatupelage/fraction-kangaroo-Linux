#ifndef BIGINT256_H
#define BIGINT256_H

#include <cstdint>
#include <string>
#include <array>

// 256-bit integer represented as 32 bytes (big-endian for libsecp256k1 compatibility)
// Compatible with secp256k1 scalar operations
class BigInt256 {
public:
    // Constructors
    BigInt256();
    explicit BigInt256(uint64_t value);
    explicit BigInt256(const std::string& hex);

    // Static factory methods
    static BigInt256 FromHex(const std::string& hex);
    static BigInt256 Zero();
    static BigInt256 One();

    // Hex string conversion
    void SetHex(const std::string& hex);
    std::string GetHex() const;

    // Comparison operators
    bool IsZero() const;
    bool IsNonZero() const;
    int Compare(const BigInt256& other) const; // Returns -1, 0, 1
    bool operator==(const BigInt256& other) const;
    bool operator!=(const BigInt256& other) const;
    bool operator<(const BigInt256& other) const;
    bool operator>(const BigInt256& other) const;
    bool operator<=(const BigInt256& other) const;
    bool operator>=(const BigInt256& other) const;

    // Bit operations
    bool TestBit(int bit) const;
    void SetBit(int bit);
    void ClearBit(int bit);
    void ShiftRight();  // Shift right by 1 bit
    void ShiftLeft();   // Shift left by 1 bit

    // Basic arithmetic (non-modular, for range manipulation)
    bool Add(const BigInt256& a, const BigInt256& b);  // this = a + b, returns carry
    bool Sub(const BigInt256& a, const BigInt256& b);  // this = a - b, returns borrow

    // Modular arithmetic (mod N, curve order)
    void AddModN(const BigInt256& a, const BigInt256& b);
    void SubModN(const BigInt256& a, const BigInt256& b);
    void MulModN(const BigInt256& a, const BigInt256& b);
    void ModInvN(const BigInt256& a); // Modular inverse mod N using GMP

    // For field operations (mod P) - used internally by Secp256k1 class
    void AddMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod);
    void SubMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod);
    void MulMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod);
    void ModInv(const BigInt256& a, const BigInt256& mod);

    // Helper functions
    void SetZero();
    void SetOne();
    void Neg();  // Two's complement negation

    // Access to raw bytes (big-endian, 32 bytes)
    const uint8_t* data() const { return bytes.data(); }
    uint8_t* data() { return bytes.data(); }

private:
    // Store as 32 bytes in big-endian order (compatible with libsecp256k1)
    std::array<uint8_t, 32> bytes;

    // Curve order N (secp256k1)
    static const BigInt256& GetN();
};

#endif // BIGINT256_H
