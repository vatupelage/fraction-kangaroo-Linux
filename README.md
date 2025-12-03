# FractionKangaroo Linux

A C++ implementation of the FractionKangaroo wrapper for Linux systems. This wrapper implements the "fraction algorithm" which divides the search space and transforms public keys, then calls JeanLucPons' Kangaroo executable to solve each subproblem.

## Overview

FractionKangaroo is **NOT** a replacement for the Kangaroo solver. It is a wrapper that:

1. Divides the search range by a power of 2 (divisor = 2^dbit)
2. Iterates through each fraction (0 to divisor-1)
3. For each fraction, transforms the public key
4. Calls the Kangaroo solver on the transformed problem
5. Reconstructs the full private key when found

## Prerequisites

- GCC 9+ or Clang 10+
- CMake 3.16+
- OpenSSL development libraries (for SHA1 hashing)
- JeanLucPons' Kangaroo executable (should be in the same directory or specified path)

### Installing Dependencies

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install build-essential cmake libssl-dev
```

**Fedora/RHEL:**
```bash
sudo dnf install gcc-c++ cmake openssl-devel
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
make
```

The executable will be created as `build/FractionKangaroo`.

### Build Options

- **USE_GMP**: Enable GMP library for big integer arithmetic (not implemented yet)
  ```bash
  cmake -DUSE_GMP=ON ..
  ```

- **BUILD_TESTS**: Build unit tests (default: ON)
  ```bash
  cmake -DBUILD_TESTS=OFF ..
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

### Fraction Algorithm Parameters

- `-dbit <n>` - Divisor bits (divisor = 2^n, default: 6)
  - Higher values divide the range into more pieces
  - Each piece is smaller and faster to solve
  - More iterations required to cover full range

- `-pos <hex>` - Starting position for recovery/distributed mode (default: 0)
  - Useful for distributed computation across multiple machines
  - Each machine can work on different positions

### Checkpoint Parameters

- `-wl <file>` - Load checkpoint/recovery file
  - Resume from a previously saved state

- `-wt <seconds>` - Checkpoint save interval (default: 180, minimum: 30)
  - Automatically saves progress periodically

### Kangaroo Parameters

These are passed through to the Kangaroo solver:

- `-dp <n>` - Distinguished point bits (default: auto-calculated)
- `-maxm <float>` - Max operations multiplier (default: 2.0)
- `-t <n>` - CPU threads
- `-gpu` - Enable GPU
- `-gpuid <n>` - GPU device ID
- `-g <x,y>` - Grid size

### Examples

#### Example 1: Puzzle #80 (79-bit range)

```bash
./FractionKangaroo \
  -gpu -gpuid 0 -g 88,128 \
  -dp 16 -maxm 2 -dbit 6 \
  -pk 80000000000000000000 \
  -pke ffffffffffffffffffff \
  -pb 037e1238f7b1ce757df94faa9a2eb261bf0aeb9f84dbf81212104e78931c2a19dc
```

#### Example 2: With custom checkpoint interval

```bash
./FractionKangaroo \
  -t 8 \
  -dp 18 -maxm 2.5 -dbit 8 \
  -pk 100000000000000000 \
  -pke 1ffffffffffffffffff \
  -pb 02...yourpubkey... \
  -wt 300
```

#### Example 3: Resume from checkpoint

```bash
./FractionKangaroo \
  -gpu -gpuid 0 -g 88,128 \
  -dp 16 -maxm 2 -dbit 6 \
  -pk 80000000000000000000 \
  -pke ffffffffffffffffffff \
  -pb 037e1238f7b1ce757df94faa9a2eb261bf0aeb9f84dbf81212104e78931c2a19dc \
  -wl currentwork.txt
```

#### Example 4: Distributed computation

Machine 1:
```bash
./FractionKangaroo -dbit 6 -pos 0 ... (will search positions 0)
```

Machine 2:
```bash
./FractionKangaroo -dbit 6 -pos 10 ... (will search positions 16 onwards)
```

## Output Files

- **win.txt** - Found private keys are appended to this file
  ```
  KEY: 0x<private_key_hex>
  PUB: <compressed_public_key>
  ```

- **currentwork.txt** - Checkpoint file (automatically saved)
  - Contains current position, transformed pubkey, fraction accumulator
  - Used for recovery with `-wl` parameter

- **inkangaroo.txt** - Job file for Kangaroo (temporary)

- **kangaroo_result.txt** - Output from Kangaroo solver (temporary)

## How the Fraction Algorithm Works

1. **Divide the range**: Range is divided by 2^dbit
   ```
   divided_range_start = range_start >> dbit
   divided_range_end = range_end >> dbit
   ```

2. **Compute fraction point**: `G / 2^dbit` where G is the generator

3. **For each position** (0 to 2^dbit - 1):
   - Compute `fraction_accumulator = fraction_point * position`
   - Transform target pubkey: `search_pubkey = (target_pubkey / 2^dbit) - fraction_accumulator`
   - Shift to start at zero: `shifted_pubkey = search_pubkey - (G * divided_range_start)`
   - Run Kangaroo on `[0, divided_range_width]` with `shifted_pubkey`
   - If found: `full_key = ((kangaroo_result + divided_range_start) * 2^dbit) + position`

## Performance Considerations

### Choosing `dbit` Value

- **Small dbit (e.g., 4-6)**:
  - Fewer iterations (16-64 positions)
  - Each Kangaroo search is larger
  - Good for GPU acceleration

- **Large dbit (e.g., 10-16)**:
  - Many iterations (1024-65536 positions)
  - Each Kangaroo search is smaller
  - Better for distributed computation

### Distinguished Point Bits (`dp`)

- Auto-calculated based on range size
- Can be manually set for optimization
- Higher DP = less memory, more computation
- Lower DP = more memory, less computation

## Troubleshooting

### "Cannot find Kangaroo executable"

Make sure the Kangaroo executable is in the same directory or specify the path:
```bash
# Option 1: Copy Kangaroo to the same directory
cp /path/to/Kangaroo .

# Option 2: Modify kangaroo_path in source code
# (Future: add -kangaroo parameter)
```

### "Kangaroo did not find key in this range"

This is normal! It means the key was not in that particular fraction. The wrapper will automatically move to the next position.

### "Key verification failed"

This indicates a bug in the key reconstruction logic. Please report this issue with:
- The command you ran
- The Kangaroo output
- The reconstructed key

### Checkpoint file mismatch

If you see "Recovery file configuration does not match", it means:
- You changed the range (`-pk`, `-pke`)
- You changed the target pubkey (`-pb`)
- You changed the divisor (`-dbit`)

The checkpoint file is only compatible with the exact same configuration.

## Differences from Windows Version

1. **Platform**: Linux instead of Windows
2. **Language**: C++ instead of PureBasic
3. **Dependencies**: OpenSSL instead of WinAPI
4. **Process execution**: fork/exec instead of WinAPI process creation
5. **File I/O**: POSIX instead of WinAPI

## Algorithm Verification

The C++ implementation follows the exact same algorithm as the PureBasic original:

- Same curve constants (secp256k1)
- Same point operations (affine coordinates)
- Same fraction algorithm logic
- Same key reconstruction formula

## Contributing

Bug reports and pull requests are welcome. Please ensure:

1. Code follows the existing style
2. All tests pass
3. Memory leaks are checked with valgrind
4. Documentation is updated

## License

This is a reimplementation for educational purposes. Please respect the original author's work.

## Credits

- Original FractionKangaroo: Windows PureBasic version
- Kangaroo solver: JeanLucPons
- Linux C++ reimplementation: This project

## Support

For issues specific to this Linux implementation, please check:
1. This README
2. Build logs for compilation errors
3. Kangaroo documentation for solver-specific issues
