#ifndef SECP256K1_WRAPPER_H
#define SECP256K1_WRAPPER_H

#include "BigInt256.h"
#include <string>

// Include libsecp256k1 header
#include <secp256k1.h>


// Elliptic curve point in affine coordinates
struct Point {
    BigInt256 x;
    BigInt256 y;
    bool is_infinity;

    Point() : is_infinity(true) {}
    Point(const BigInt256& x_, const BigInt256& y_)
        : x(x_), y(y_), is_infinity(false) {}

    bool IsInfinity() const { return is_infinity; }
    void SetInfinity() { is_infinity = true; }

    bool operator==(const Point& other) const {
        if (is_infinity && other.is_infinity) return true;
        if (is_infinity || other.is_infinity) return false;
        return x == other.x && y == other.y;
    }
};

// secp256k1 curve operations using libsecp256k1
class Secp256k1 {
public:
    // Curve constants
    BigInt256 P;  // Field prime
    BigInt256 N;  // Order of generator
    Point G;      // Generator point

    Secp256k1();
    ~Secp256k1();

    // Point operations
    Point Add(const Point& a, const Point& b) const;
    Point Double(const Point& a) const;
    Point Multiply(const Point& point, const BigInt256& scalar) const;
    Point Negate(const Point& point) const;

    // Point division: P / k = P * (k^-1 mod N)
    Point Divide(const Point& point, const BigInt256& divisor) const;

    // Public key operations
    Point ParsePublicKey(const std::string& pubkey_hex) const;
    std::string SerializePublicKey(const Point& point, bool compressed = true) const;

    // Compute Y coordinate from X (two solutions, use parity to select)
    bool GetYFromX(const BigInt256& x, BigInt256& y, bool odd_y) const;

    // Verify point is on curve
    bool IsOnCurve(const Point& point) const;

private:
    // libsecp256k1 context (singleton pattern)
    static secp256k1_context* GetContext();

    // Helper conversions
    secp256k1_pubkey PointToSecp256k1(const Point& point) const;
    Point Secp256k1ToPoint(const secp256k1_pubkey& pubkey) const;

    // Field arithmetic helpers (using GMP for operations not in libsecp256k1)
    void FieldAdd(BigInt256& result, const BigInt256& a, const BigInt256& b) const;
    void FieldSub(BigInt256& result, const BigInt256& a, const BigInt256& b) const;
    void FieldMul(BigInt256& result, const BigInt256& a, const BigInt256& b) const;
    void FieldInv(BigInt256& result, const BigInt256& a) const;
    void FieldSqrt(BigInt256& result, const BigInt256& a) const;
};

#endif // SECP256K1_WRAPPER_H
