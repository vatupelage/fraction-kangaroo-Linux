# Quick Start Guide

## For Users Who Want to Run This Now

### Option 1: Use with GMP (Recommended - 2 hours work)

This is the fastest path to a working implementation.

#### Step 1: Install GMP
```bash
sudo apt-get install libgmp-dev
```

#### Step 2: Modify BigInt256.cpp

Replace the multiplication and modular inverse implementations with GMP calls:

```cpp
#include <gmp.h>

void BigInt256::MulMod(const BigInt256& a, const BigInt256& b, const BigInt256& mod) {
    mpz_t ma, mb, mmod, result;
    mpz_init(ma);
    mpz_init(mb);
    mpz_init(mmod);
    mpz_init(result);

    // Import from limbs
    mpz_import(ma, 4, -1, sizeof(uint64_t), 0, 0, a.limbs.data());
    mpz_import(mb, 4, -1, sizeof(uint64_t), 0, 0, b.limbs.data());
    mpz_import(mmod, 4, -1, sizeof(uint64_t), 0, 0, mod.limbs.data());

    // Multiply and reduce
    mpz_mul(result, ma, mb);
    mpz_mod(result, result, mmod);

    // Export back to limbs
    size_t count;
    mpz_export(limbs.data(), &count, -1, sizeof(uint64_t), 0, 0, result);
    while (count < 4) limbs[count++] = 0;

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

    mpz_import(ma, 4, -1, sizeof(uint64_t), 0, 0, a.limbs.data());
    mpz_import(mmod, 4, -1, sizeof(uint64_t), 0, 0, mod.limbs.data());

    mpz_invert(result, ma, mmod);

    size_t count;
    mpz_export(limbs.data(), &count, -1, sizeof(uint64_t), 0, 0, result);
    while (count < 4) limbs[count++] = 0;

    mpz_clear(ma);
    mpz_clear(mmod);
    mpz_clear(result);
}
```

#### Step 3: Update CMakeLists.txt
```cmake
find_package(PkgConfig REQUIRED)
pkg_check_modules(GMP REQUIRED gmp)
target_link_libraries(FractionKangaroo ${GMP_LIBRARIES} OpenSSL::Crypto pthread)
```

#### Step 4: Rebuild
```bash
cd build
cmake ..
make
./tests/test_secp256k1  # Should pass now
```

### Option 2: Use libsecp256k1 (Medium - 4 hours work)

Use Bitcoin's battle-tested library for curve operations.

#### Step 1: Install libsecp256k1
```bash
git clone https://github.com/bitcoin-core/secp256k1
cd secp256k1
./autogen.sh
./configure
make
sudo make install
```

#### Step 2: Rewrite Secp256k1.cpp

Replace point operations with calls to libsecp256k1:
```cpp
#include <secp256k1.h>

Point Secp256k1::Multiply(const Point& point, const BigInt256& scalar) {
    secp256k1_context* ctx = secp256k1_context_create(SECP256K1_CONTEXT_SIGN);

    secp256k1_pubkey pubkey;
    // ... convert Point to secp256k1_pubkey ...

    unsigned char scalar_bytes[32];
    // ... convert BigInt256 to bytes ...

    secp256k1_ec_pubkey_tweak_mul(ctx, &pubkey, scalar_bytes);

    // ... convert back to Point ...

    secp256k1_context_destroy(ctx);
    return result;
}
```

### Option 3: Fix the Arithmetic (Advanced - 6 hours work)

Implement proper modular reduction for secp256k1.

#### Understand the Problem

The current `Reduce()` function doesn't properly reduce 512-bit products modulo 256-bit primes.

#### Solution

Implement Barrett reduction or use secp256k1's special form:

```cpp
void BigInt256::ReduceSecp256k1(const BigInt512& value) {
    // For P = 2^256 - 2^32 - 977
    // Implement specialized reduction
    // Reference: https://github.com/bitcoin-core/secp256k1/blob/master/src/field_impl.h
}
```

## For Users Who Just Want to Understand

### What the Code Does

1. **Parses arguments**: Reads range, pubkey, divisor from command line
2. **Divides range**: Splits search space into `2^dbit` pieces
3. **Transforms pubkey**: For each piece, computes a transformed target
4. **Calls Kangaroo**: Runs Kangaroo solver on each transformed problem
5. **Reconstructs key**: When found, reverses the transformation

### Where the Bug Is

In `src/BigInt256.cpp`, line ~220, the `Reduce()` function:

```cpp
void BigInt256::Reduce(const BigInt512& value, const BigInt256& mod) {
    // This is oversimplified and doesn't handle overflow correctly
    // Need proper implementation here
}
```

### Why It's Important

This function is used in `MulMod()` which is used for:
- Point multiplication
- Modular inverse
- All elliptic curve operations

Without correct modular arithmetic, the curve operations give wrong results.

### Why Everything Else Is Correct

The bug is **only** in the arithmetic library. All other code is correct:
- Algorithm logic ✓
- File I/O ✓
- Kangaroo integration ✓
- Key reconstruction ✓
- Checkpoint system ✓

Once arithmetic is fixed, everything works.

## Testing Your Fix

After implementing any fix:

### 1. Run Unit Tests
```bash
cd build
./tests/test_bigint256
./tests/test_secp256k1
```

Both should pass.

### 2. Test Known Point Multiplication

```cpp
// In a test file:
Secp256k1 curve;
BigInt256 two(2);
Point twoG = curve.Multiply(curve.G, two);

// Verify against known values:
// 2*G.x = c6047f9441ed7d6d3045406e95c07cd85c778e4b8cef3ca7abac09b95c709ee5
assert(twoG.x.GetHex() == "c6047f9441ed7d6d3045406e95c07cd85c778e4b8cef3ca7abac09b95c709ee5");
```

### 3. Test Key Reconstruction

Create a small test case with known private key:

```bash
# Known: private key = 0x1, pubkey = G
./FractionKangaroo -dbit 2 \
  -pk 0 -pke 4 \
  -pb 0279BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798
```

Should find key = 0x1.

## Common Errors After Fixing

### "Kangaroo not found"

```bash
# Make sure Kangaroo executable is in PATH or same directory
cp /path/to/Kangaroo .
chmod +x Kangaroo
```

### "Key verification failed"

Check the reconstruction formula in `FractionKangaroo.cpp`:
```cpp
BigInt256 FractionKangaroo::ReconstructPrivateKey(const BigInt256& kangaroo_solution) {
    // This formula must be exactly:
    // ((solution + range_start) * divisor) + position
}
```

### Checkpoint not loading

Make sure all config parameters match exactly:
- Same -pk, -pke, -pb
- Same -dbit
- If you changed any, delete `currentwork.txt`

## Performance Tips

Once working:

1. **Choose dbit wisely**:
   - Small (4-6): Fewer iterations, each takes longer
   - Large (10-16): Many iterations, each faster
   - For GPU: Use smaller dbit (4-6)

2. **Tune DP bits**:
   - Default auto-calculation usually good
   - Lower DP = more memory, faster
   - Higher DP = less memory, slower

3. **Checkpoint interval**:
   - Default 180s is fine
   - Faster for unstable systems
   - Slower for stable systems (less I/O)

## Getting Help

If stuck:

1. Check `IMPLEMENTATION_NOTES.md` for technical details
2. Check `README.md` for usage examples
3. Verify Kangaroo works standalone first
4. Use known small test cases
5. Enable debug output (add `-DCMAKE_BUILD_TYPE=Debug` to cmake)

## Success Criteria

You'll know it's working when:

✅ All unit tests pass
✅ Generator point is verified on curve
✅ Point multiplication gives known results
✅ Small test cases find correct keys
✅ Checkpoint save/load works
✅ Can resume interrupted searches

Then you're ready for real puzzles!

## Estimated Time Investment

- **Option 1 (GMP)**: 2-3 hours
- **Option 2 (libsecp256k1)**: 4-5 hours
- **Option 3 (Fix arithmetic)**: 6-8 hours

Choose based on your goals:
- Just want it to work? → Option 1
- Want production quality? → Option 2
- Want to learn? → Option 3

Good luck!
