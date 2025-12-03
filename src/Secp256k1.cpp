#include "Secp256k1.h"
#include <stdexcept>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <vector>

Secp256k1::Secp256k1() {
    // Initialize curve parameters
    P.SetHex("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");
    N.SetHex("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141");

    // Generator point G
    G.x.SetHex("79BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798");
    G.y.SetHex("483ADA7726A3C4655DA4FBFC0E1108A8FD17B448A68554199C47D08FFB10D4B8");
    G.is_infinity = false;
}

Secp256k1::~Secp256k1() {
    // Context is singleton, not destroyed per-instance
}

// Singleton context for libsecp256k1
secp256k1_context* Secp256k1::GetContext() {
    static secp256k1_context* ctx = secp256k1_context_create(
        SECP256K1_CONTEXT_SIGN | SECP256K1_CONTEXT_VERIFY
    );
    return ctx;
}

// Convert Point to secp256k1_pubkey
secp256k1_pubkey Secp256k1::PointToSecp256k1(const Point& point) const {
    if (point.IsInfinity()) {
        throw std::runtime_error("Cannot convert infinity point to secp256k1_pubkey");
    }

    // Serialize to uncompressed format (65 bytes: 04 + x + y)
    uint8_t pubkey_bytes[65];
    pubkey_bytes[0] = 0x04;
    std::memcpy(pubkey_bytes + 1, point.x.data(), 32);
    std::memcpy(pubkey_bytes + 33, point.y.data(), 32);

    secp256k1_pubkey pubkey;
    if (!secp256k1_ec_pubkey_parse(GetContext(), &pubkey, pubkey_bytes, 65)) {
        throw std::runtime_error("Failed to parse public key");
    }

    return pubkey;
}

// Convert secp256k1_pubkey to Point
Point Secp256k1::Secp256k1ToPoint(const secp256k1_pubkey& pubkey) const {
    uint8_t pubkey_bytes[65];
    size_t len = 65;

    if (!secp256k1_ec_pubkey_serialize(
            GetContext(), pubkey_bytes, &len, &pubkey,
            SECP256K1_EC_UNCOMPRESSED)) {
        throw std::runtime_error("Failed to serialize public key");
    }

    if (len != 65 || pubkey_bytes[0] != 0x04) {
        throw std::runtime_error("Invalid public key serialization");
    }

    Point result;
    std::memcpy(result.x.data(), pubkey_bytes + 1, 32);
    std::memcpy(result.y.data(), pubkey_bytes + 33, 32);
    result.is_infinity = false;

    return result;
}

Point Secp256k1::Add(const Point& a, const Point& b) const {
    if (a.IsInfinity()) return b;
    if (b.IsInfinity()) return a;

    // Use secp256k1_ec_pubkey_combine
    secp256k1_pubkey pubs[2];
    pubs[0] = PointToSecp256k1(a);
    pubs[1] = PointToSecp256k1(b);

    secp256k1_pubkey result;
    const secp256k1_pubkey* pubs_ptr[2] = {&pubs[0], &pubs[1]};

    if (!secp256k1_ec_pubkey_combine(GetContext(), &result, pubs_ptr, 2)) {
        // Result is infinity (points cancel out)
        Point inf;
        inf.SetInfinity();
        return inf;
    }

    return Secp256k1ToPoint(result);
}

Point Secp256k1::Double(const Point& a) const {
    // Doubling is just adding the point to itself
    return Add(a, a);
}

Point Secp256k1::Multiply(const Point& point, const BigInt256& scalar) const {
    if (point.IsInfinity() || scalar.IsZero()) {
        Point result;
        result.SetInfinity();
        return result;
    }

    // Use secp256k1_ec_pubkey_tweak_mul
    secp256k1_pubkey pubkey = PointToSecp256k1(point);

    if (!secp256k1_ec_pubkey_tweak_mul(GetContext(), &pubkey, scalar.data())) {
        throw std::runtime_error("Point multiplication failed (result at infinity or invalid scalar)");
    }

    return Secp256k1ToPoint(pubkey);
}

Point Secp256k1::Negate(const Point& point) const {
    if (point.IsInfinity()) return point;

    secp256k1_pubkey pubkey = PointToSecp256k1(point);

    if (!secp256k1_ec_pubkey_negate(GetContext(), &pubkey)) {
        throw std::runtime_error("Point negation failed");
    }

    return Secp256k1ToPoint(pubkey);
}

Point Secp256k1::Divide(const Point& point, const BigInt256& divisor) const {
    // P / k = P * (k^-1 mod N)
    BigInt256 inv;
    inv.ModInvN(divisor);
    return Multiply(point, inv);
}

bool Secp256k1::GetYFromX(const BigInt256& x, BigInt256& y, bool odd_y) const {
    // Curve equation: y^2 = x^3 + 7 (mod P)
    BigInt256 x_cubed, seven(7), y_squared;

    FieldMul(x_cubed, x, x);
    FieldMul(x_cubed, x_cubed, x);
    FieldAdd(y_squared, x_cubed, seven);

    // Compute square root
    FieldSqrt(y, y_squared);

    // Verify it's a valid square root
    BigInt256 check;
    FieldMul(check, y, y);
    if (check != y_squared) {
        return false; // No valid Y for this X
    }

    // Select correct root based on parity
    bool y_is_odd = y.TestBit(0);
    if (y_is_odd != odd_y) {
        FieldSub(y, P, y);
    }

    return true;
}

bool Secp256k1::IsOnCurve(const Point& point) const {
    if (point.IsInfinity()) return true;

    // Check: y^2 = x^3 + 7 (mod P)
    BigInt256 lhs, rhs, x_cubed, seven(7);

    FieldMul(lhs, point.y, point.y);
    FieldMul(x_cubed, point.x, point.x);
    FieldMul(x_cubed, x_cubed, point.x);
    FieldAdd(rhs, x_cubed, seven);

    return lhs == rhs;
}

Point Secp256k1::ParsePublicKey(const std::string& pubkey_hex) const {
    std::string hex = pubkey_hex;

    // Remove 0x prefix if present
    if (hex.substr(0, 2) == "0x" || hex.substr(0, 2) == "0X") {
        hex = hex.substr(2);
    }

    // Convert to lowercase
    std::transform(hex.begin(), hex.end(), hex.begin(), ::tolower);

    // Convert hex string to bytes
    std::vector<uint8_t> pubkey_bytes;
    for (size_t i = 0; i < hex.length(); i += 2) {
        std::string byte_str = hex.substr(i, 2);
        pubkey_bytes.push_back(static_cast<uint8_t>(std::stoul(byte_str, nullptr, 16)));
    }

    // Parse using libsecp256k1
    secp256k1_pubkey pubkey;
    if (!secp256k1_ec_pubkey_parse(GetContext(), &pubkey,
                                    pubkey_bytes.data(), pubkey_bytes.size())) {
        throw std::invalid_argument("Failed to parse public key");
    }

    Point result = Secp256k1ToPoint(pubkey);

    if (!IsOnCurve(result)) {
        throw std::invalid_argument("Public key point is not on curve");
    }

    return result;
}

std::string Secp256k1::SerializePublicKey(const Point& point, bool compressed) const {
    if (point.IsInfinity()) {
        return "00";
    }

    secp256k1_pubkey pubkey = PointToSecp256k1(point);

    uint8_t output[65];
    size_t output_len = compressed ? 33 : 65;

    if (!secp256k1_ec_pubkey_serialize(
            GetContext(), output, &output_len, &pubkey,
            compressed ? SECP256K1_EC_COMPRESSED : SECP256K1_EC_UNCOMPRESSED)) {
        throw std::runtime_error("Failed to serialize public key");
    }

    // Convert to hex string
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < output_len; i++) {
        oss << std::setw(2) << static_cast<int>(output[i]);
    }

    return oss.str();
}

// Field arithmetic helpers using GMP
void Secp256k1::FieldAdd(BigInt256& result, const BigInt256& a, const BigInt256& b) const {
    result.AddMod(a, b, P);
}

void Secp256k1::FieldSub(BigInt256& result, const BigInt256& a, const BigInt256& b) const {
    result.SubMod(a, b, P);
}

void Secp256k1::FieldMul(BigInt256& result, const BigInt256& a, const BigInt256& b) const {
    result.MulMod(a, b, P);
}

void Secp256k1::FieldInv(BigInt256& result, const BigInt256& a) const {
    result.ModInv(a, P);
}

void Secp256k1::FieldSqrt(BigInt256& result, const BigInt256& a) const {
    // For secp256k1, P ≡ 3 (mod 4), so sqrt(a) = a^((P+1)/4) mod P
    BigInt256 exponent = P;
    BigInt256 one(1);
    BigInt256 temp;
    temp.Add(exponent, one);
    exponent = temp;
    exponent.ShiftRight();
    exponent.ShiftRight();

    // Compute a^exponent mod P using square-and-multiply
    result.SetOne();
    BigInt256 base = a;

    for (int i = 0; i < 256; i++) {
        if (exponent.TestBit(i)) {
            BigInt256 temp_mul;
            temp_mul.MulMod(result, base, P);
            result = temp_mul;
        }
        BigInt256 temp_sq;
        temp_sq.MulMod(base, base, P);
        base = temp_sq;
    }
}
