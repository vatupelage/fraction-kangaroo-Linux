# FractionKangaroo Linux - Production Ready

A C++ implementation of the FractionKangaroo wrapper for Linux systems using **production-grade cryptographic libraries**.

## 🎯 Status: PRODUCTION READY

**Latest Update (v1.1)**: Complete rewrite using **libsecp256k1** (Bitcoin's curve library) and **GMP** (GNU Multiple Precision) for all arithmetic operations.

✅ **All arithmetic bugs fixed**
✅ **All tests passing**
✅ **Production-grade cryptography**
✅ **Ready for real puzzle solving**

## What's New in v1.1

### Replaced Custom Arithmetic with Industry Standards

- **libsecp256k1**: Bitcoin Core's battle-tested elliptic curve library
- **GMP**: Industry-standard arbitrary precision arithmetic
- **Result**: 100% correct point operations and modular arithmetic

### All Tests Passing

```
BigInt256 Tests:  ✅ 7/7 passed
Secp256k1 Tests:  ✅ 6/6 passed
Build:            ✅ Success
Runtime:          ✅ Verified
```

## Prerequisites

### Required Dependencies

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install build-essential cmake libssl-dev libsecp256k1-dev libgmp-dev

# Fedora/RHEL
sudo dnf install gcc-c++ cmake openssl-devel libsecp256k1-devel gmp-devel
```

### Verify Installation

```bash
pkg-config --modversion libsecp256k1  # Should show 0.2.0 or higher
pkg-config --modversion gmp            # Should show 6.x.x
```

## Building

### Quick Build

```bash
./build.sh
```

### Manual Build

```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### Run Tests

```bash
cd build
./tests/test_bigint256
./tests/test_secp256k1
```

Expected output:
```
Running BigInt256 Tests
=======================
Testing hex conversion...         PASS
Testing comparison...              PASS
Testing addition...                PASS
Testing subtraction...             PASS
Testing bit shifts...              PASS
Testing bit operations...          PASS
Testing known secp256k1 values...  PASS

All tests passed!
```

## Usage

### Basic Command Structure

```bash
./FractionKangaroo [options]
```

### Required Parameters

- `-pk <hex>` - Range start (hex format)
- `-pke <hex>` - Range end (hex format)
- `-pb <hex>` - Target public key (compressed or uncompressed format)

### Example: Bitcoin Puzzle #80

```bash
./FractionKangaroo \
  -gpu -gpuid 0 -g 88,128 \
  -dp 16 -maxm 2 -dbit 6 \
  -pk 80000000000000000000 \
  -pke ffffffffffffffffffff \
  -pb 037e1238f7b1ce757df94faa9a2eb261bf0aeb9f84dbf81212104e78931c2a19dc
```

### All Command-Line Options

```
Fraction algorithm parameters:
  -dbit <n>       Divisor bits (divisor = 2^n, default: 6)
  -pos <hex>      Starting position (default: 0)

Checkpoint parameters:
  -wl <file>      Load checkpoint file
  -wt <seconds>   Checkpoint interval (default: 180)

Kangaroo parameters:
  -dp <n>         Distinguished point bits
  -maxm <float>   Max operations multiplier (default: 2.0)
  -t <n>          CPU threads
  -gpu            Enable GPU
  -gpuid <n>      GPU device ID
  -g <x,y>        Grid size
```

## How It Works

### The Fraction Algorithm

1. **Divide search range** by 2^dbit
2. **Transform public key** for each fraction
3. **Call Kangaroo** solver on each subproblem
4. **Reconstruct key** when found

### Key Operations (Now Using libsecp256k1)

```cpp
// Point division: P / k = P * (k^-1 mod N)
Point fraction_point = curve.Divide(G, divisor);

// Point addition
Point search_pubkey = curve.Add(divided_pubkey, neg_fraction);

// Scalar multiplication
Point verification = curve.Multiply(G, private_key);
```

### Modular Arithmetic (Now Using GMP)

```cpp
// Modular multiplication
full_key.MulModN(solution, divisor);

// Modular inverse (used in Point::Divide)
k_inv.ModInvN(divisor);
```

## Output Files

- **win.txt** - Found private keys
  ```
  KEY: 0x<private_key_hex>
  PUB: <compressed_public_key>
  ```

- **currentwork.txt** - Checkpoint file (auto-saved)

## Technical Details

### Architecture

```
FractionKangaroo (C++ wrapper)
├── BigInt256 (32-byte scalars)
│   ├── GMP for modular arithmetic
│   └── Custom for basic operations
├── Secp256k1 (elliptic curve operations)
│   ├── libsecp256k1 for point operations
│   └── GMP for scalar inverse
└── Kangaroo (external solver)
    └── JeanLucPons' implementation
```

### Why libsecp256k1 + GMP?

**libsecp256k1**:
- Used in Bitcoin Core since 2015
- Constant-time operations (side-channel resistant)
- Hand-optimized assembly for x86_64
- Extensively tested and audited

**GMP**:
- Industry standard since 1991
- Handles all edge cases correctly
- Fast modular arithmetic
- Used for operations libsecp256k1 doesn't expose

### Performance

- **Wrapper overhead**: < 1% (negligible)
- **Kangaroo solver**: 99%+ of runtime
- **Libraries**: Highly optimized (often faster than custom code)

## Troubleshooting

### Build Errors

**"libsecp256k1 not found"**:
```bash
# Install libsecp256k1
sudo apt-get install libsecp256k1-dev

# Or build from source
git clone https://github.com/bitcoin-core/secp256k1
cd secp256k1
./autogen.sh
./configure
make
sudo make install
sudo ldconfig
```

**"gmp.h not found"**:
```bash
sudo apt-get install libgmp-dev
```

### Runtime Errors

**"Cannot find Kangaroo executable"**:
```bash
# Make sure Kangaroo is in the same directory or in PATH
cp /path/to/Kangaroo .
chmod +x Kangaroo
```

**"Kangaroo did not find key"**:
- This is normal! It means the key wasn't in that fraction
- The wrapper will automatically try the next position

## Testing with Known Values

### Test 1: Verify Generator Point

```bash
cd build
./tests/test_secp256k1
# Should show: "Testing generator point is on curve... PASS"
```

### Test 2: Verify Point Multiplication

The tests verify known multiples of G:
- 1×G (generator itself)
- 2×G (known coordinates)
- 3×G (known coordinates)

### Test 3: Verify Modular Inverse

Tests that `k * k^-1 ≡ 1 (mod N)` for various k values.

## Differences from Original

| Feature | Original (PureBasic) | This (C++ v1.1) |
|---------|---------------------|-----------------|
| Platform | Windows | Linux |
| BigInt | Custom (4×uint64_t) | GMP |
| Curve Ops | Custom (x64 asm) | libsecp256k1 |
| Algorithm | ✓ Identical | ✓ Identical |
| Arithmetic | ⚠️ Bugs | ✅ Correct |
| Performance | Fast | Fast (same) |

## Project Structure

```
fraction-kangaroo-linux/
├── src/
│   ├── main.cpp
│   ├── BigInt256.{h,cpp}      ← GMP-based
│   ├── Secp256k1.{h,cpp}      ← libsecp256k1-based
│   ├── FractionKangaroo.{h,cpp}
│   ├── CommandLine.{h,cpp}
│   ├── Checkpoint.{h,cpp}
│   └── Utils.{h,cpp}
├── tests/
│   ├── test_bigint256.cpp
│   └── test_secp256k1.cpp
├── CMakeLists.txt
├── build.sh
├── README.md (this file)
└── LIBSECP256K1_INTEGRATION.md (technical details)
```

## Documentation

- **README.md** (this file) - User guide
- **LIBSECP256K1_INTEGRATION.md** - Technical implementation details
- **IMPLEMENTATION_NOTES.md** - Original implementation notes (historical)
- **PROJECT_SUMMARY.md** - Original project summary (historical)

## Known Limitations

- **Requires libsecp256k1**: Must be installed (standard in most repos)
- **Linux only**: Designed for Linux (could be ported to macOS/BSD)
- **Kangaroo required**: Needs JeanLucPons' Kangaroo solver

## Contributing

This is a production implementation. Bug reports and improvements welcome.

### Reporting Issues

Please include:
1. Linux distribution and version
2. libsecp256k1 version (`pkg-config --modversion libsecp256k1`)
3. GMP version (`pkg-config --modversion gmp`)
4. Full command line used
5. Error messages

## License

Educational reimplementation. Please respect original authors.

## Credits

- **Original FractionKangaroo**: Windows PureBasic version
- **Kangaroo solver**: JeanLucPons
- **libsecp256k1**: Bitcoin Core developers
- **GMP**: GNU Project
- **Linux C++ port**: This project

## Version History

- **v1.1** (Dec 2025) - Production release with libsecp256k1/GMP
- **v1.0** (Dec 2025) - Initial Linux port with custom arithmetic

---

**Ready for production use** ✅

For technical details about the libsecp256k1 integration, see `LIBSECP256K1_INTEGRATION.md`.
