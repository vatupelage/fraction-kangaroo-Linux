# FractionKangaroo - How to Use

## Table of Contents
1. [Overview](#overview)
2. [Prerequisites](#prerequisites)
3. [Installation](#installation)
4. [Configuration](#configuration)
5. [Basic Usage](#basic-usage)
6. [Parameter Guide](#parameter-guide)
7. [Choosing the Right dbit Value](#choosing-the-right-dbit-value)
8. [Advanced Usage](#advanced-usage)
9. [Troubleshooting](#troubleshooting)

---

## Overview

FractionKangaroo is an advanced Bitcoin private key recovery tool that combines fractional key space division with Pollard's Kangaroo algorithm. It divides a large search space into smaller fractions and systematically searches each one using the Kangaroo-256 solver.

**How it works:**
1. Takes a large key range and divides it by 2^dbit (e.g., dbit=6 creates 64 positions)
2. For each position (0 to divisor-1), transforms the public key
3. Uses Kangaroo-256 to search the divided range for that position
4. Reconstructs the full private key when found

---

## Prerequisites

### Required Software
- **Linux OS** (tested on Ubuntu/Debian/WSL2)
- **CMake** 3.10 or higher
- **GCC/G++** with C++17 support
- **CUDA Toolkit** (for GPU acceleration)
- **Kangaroo-256** binary ([NotATether's version](https://github.com/NotATether/kangaroo-256))

### Hardware Requirements
- **NVIDIA GPU** with CUDA support (recommended for practical use)
- Sufficient RAM (depends on range size, typically 100MB-1GB)

---

## Installation

### 1. Clone or Download the Repository

```bash
git clone <your-repo-url>
cd fraction-kangaroo-linux
```

### 2. Install Kangaroo-256

Download or compile the Kangaroo-256 binary:

```bash
# Example: Download from releases
wget https://github.com/NotATether/kangaroo-256/releases/download/vX.X/kangaroo-256
chmod +x kangaroo-256

# Move to a permanent location
sudo mv kangaroo-256 /usr/local/bin/
# OR keep it in the parent directory
mv kangaroo-256 ../
```

### 3. Build FractionKangaroo

```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

If build succeeds, you'll see:
```
[100%] Built target FractionKangaroo
```

---

## Configuration

### Changing the Kangaroo-256 Path

By default, FractionKangaroo looks for Kangaroo-256 at:
```
/home/vidura/FractionKangaroo/Kangaroo-256/kangaroo-256
```

To change this, edit `src/Config.h`:

```cpp
// Default Kangaroo-256 path
std::string kangaroo_path = "/path/to/your/kangaroo-256";
```

Or use an absolute path in your shell:

```bash
# Create a symlink to your kangaroo-256 location
ln -s /usr/local/bin/kangaroo-256 /home/vidura/FractionKangaroo/Kangaroo-256/kangaroo-256
```

After changing, rebuild:
```bash
cd build
make
```

---

## Basic Usage

### Simple Example

```bash
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 \
  -t 0 \
  -gpu \
  -dp 10
```

**What this does:**
- Searches range `0x800000000000000` to `0xfffffffffffffff`
- For public key `0348e843...`
- Divides into 64 positions (2^6)
- Uses GPU only (0 CPU threads)
- With distinguished point bits = 10

### Command Syntax

```bash
./FractionKangaroo [required parameters] [optional parameters]
```

---

## Parameter Guide

### Required Parameters

| Parameter | Description | Example |
|-----------|-------------|---------|
| `-pk <hex>` | Range start in hexadecimal | `-pk 800000000000000` |
| `-pke <hex>` | Range end in hexadecimal | `-pke fffffffffffffff` |
| `-pb <hex>` | Target public key (compressed or uncompressed) | `-pb 0348e843dc5b1bd246...` |

### Fraction Algorithm Parameters

| Parameter | Description | Default | Recommended |
|-----------|-------------|---------|-------------|
| `-dbit <n>` | Divisor bits (creates 2^n positions) | 6 | See [Choosing dbit](#choosing-the-right-dbit-value) |
| `-pos <hex>` | Starting position (for recovery/testing) | 0 | Use for resuming |

### Kangaroo Parameters

| Parameter | Description | Default | Notes |
|-----------|-------------|---------|-------|
| `-dp <n>` | Distinguished point bits | Auto | Higher = less RAM, slower |
| `-maxm <float>` | Max operations multiplier | 2.0 | Higher = longer search |
| `-t <n>` | Number of CPU threads | 0 | 0 = GPU only |
| `-gpu` | Enable GPU acceleration | Disabled | **Highly recommended** |
| `-gpuid <n>` | GPU device ID | 0 | For multi-GPU systems |
| `-g <x,y>` | GPU grid size | Auto | Advanced tuning |

### Checkpoint Parameters

| Parameter | Description | Default |
|-----------|-------------|---------|
| `-wl <file>` | Load checkpoint/recovery file | None |
| `-wt <seconds>` | Checkpoint save interval | 180 | Minimum: 30 |

---

## Choosing the Right dbit Value

The `-dbit` parameter is **critical** for performance. It determines how many positions the range is divided into.

### Formula

```
Number of positions = 2^dbit
Divisor = 2^dbit
```

### Guidelines

| Range Size (bits) | Recommended dbit | Positions | Search Size per Position |
|-------------------|------------------|-----------|--------------------------|
| 40-45 | 4-5 | 16-32 | ~2^35-2^40 |
| 46-50 | 5-6 | 32-64 | ~2^40-2^45 |
| 51-55 | 6-7 | 64-128 | ~2^44-2^49 |
| 56-60 | 7-8 | 128-256 | ~2^48-2^53 |
| 61-65 | 8-9 | 256-512 | ~2^52-2^57 |
| 66-70 | 9-10 | 512-1024 | ~2^56-2^61 |

### How to Calculate

1. **Find your range width:**
   ```
   Range width = range_end - range_start
   Bits in range ≈ log2(range_width)
   ```

2. **Example:**
   - Range: `0x800000000000000` to `0xfffffffffffffff`
   - Width: `0x7ffffffffffffff` ≈ 2^59
   - Bits: 59
   - **Recommended dbit: 7-8**

3. **Verification:**
   ```
   Divided range width = original_width / 2^dbit
   Should be between 2^45 and 2^55 for optimal Kangaroo performance
   ```

### Trade-offs

**Higher dbit (more positions):**
- ✅ Smaller search space per position (faster Kangaroo)
- ✅ Better for very large ranges
- ❌ More positions to search
- ❌ Overhead from position switching

**Lower dbit (fewer positions):**
- ✅ Fewer positions to iterate through
- ❌ Larger search space per position (slower Kangaroo)
- ❌ May hit Kangaroo's practical limits

### Sweet Spot

For most cases:
- **dbit = 6 to 8** (64 to 256 positions)
- Divided range width: **2^48 to 2^54**

---

## Advanced Usage

### Starting from a Specific Position

If you know approximately where the key is:

```bash
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 \
  -pos 3e \
  -t 0 -gpu -dp 10
```

This starts at position `0x3e` (62) instead of 0.

### Recovery from Checkpoint

FractionKangaroo automatically saves progress every 180 seconds (configurable).

To resume:

```bash
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 \
  -wl currentwork.txt \
  -t 0 -gpu -dp 10
```

**Note:** The checkpoint file must match the same configuration (range, pubkey, dbit).

### Custom Checkpoint Interval

Save more frequently (useful for long searches):

```bash
./FractionKangaroo \
  -pk ... -pke ... -pb ... \
  -dbit 6 \
  -wt 60 \
  -t 0 -gpu -dp 10
```

This saves every 60 seconds.

### Multi-GPU Systems

Specify which GPU to use:

```bash
./FractionKangaroo \
  -pk ... -pke ... -pb ... \
  -dbit 6 \
  -gpu -gpuid 1 \
  -t 0 -dp 10
```

### Tuning GPU Grid Size

For advanced users who want to optimize GPU performance:

```bash
./FractionKangaroo \
  -pk ... -pke ... -pb ... \
  -dbit 6 \
  -gpu -g 88,256 \
  -t 0 -dp 10
```

The grid size depends on your GPU model. Check Kangaroo-256 documentation.

### Distinguished Point Tuning

- **Lower `-dp`** (e.g., 8): Uses more RAM, finds collisions faster
- **Higher `-dp`** (e.g., 12-14): Uses less RAM, slightly slower
- **Auto** (omit `-dp`): Kangaroo calculates based on range size

For ranges ~2^50-2^55, `-dp 10` is usually optimal.

---

## Troubleshooting

### "Cannot find Kangaroo-256 binary"

**Solution:** Update the path in `src/Config.h` or create a symlink:
```bash
ln -s /usr/local/bin/kangaroo-256 /home/vidura/FractionKangaroo/Kangaroo-256/kangaroo-256
```

### "GPU not detected" or "CUDA error"

**Check CUDA installation:**
```bash
nvidia-smi
nvcc --version
```

**Solution:** Install NVIDIA drivers and CUDA toolkit.

### "Range start cannot be zero"

The algorithm requires a non-zero starting range.

**Solution:** Start from at least `0x1` or `0x1000000000000000`.

### "Kangaroo did not find key in this range"

This is **normal behavior** if the key is not in the current position.

The program will automatically move to the next position and continue searching.

### Very Slow Performance

**Possible causes:**
1. **dbit too low** - Divided range is too large for Kangaroo
   - Solution: Increase dbit by 1-2
2. **Not using GPU** - CPU-only is 10-100x slower
   - Solution: Add `-gpu` flag
3. **Wrong dp value** - Too high or too low
   - Solution: Try auto (omit `-dp`) or use `-dp 10`

### Out of Memory Error

**Solution:** Increase `-dp` value to reduce RAM usage:
```bash
-dp 12
```

Or close other applications.

### Found Key Doesn't Match Expected

1. **Check public key** - Ensure it's the correct one (compressed or uncompressed both work)
2. **Check range** - Ensure the range actually contains the private key
3. **Check endianness** - Hexadecimal values should be in big-endian format

---

## Output Files

FractionKangaroo creates several files:

| File | Description | Safe to Delete? |
|------|-------------|-----------------|
| `currentwork.txt` | Checkpoint save file | No (needed for recovery) |
| `win.txt` | Contains found private keys | No (your results!) |
| `inkangaroo.txt` | Temporary Kangaroo input | Yes (regenerated) |
| `kangaroo_result.txt` | Temporary Kangaroo output | Yes (regenerated) |
| `kangaroo_stdout.txt` | Kangaroo console output | Yes (regenerated) |

---

## Performance Expectations

**Example: 2^60 range, dbit=7 (128 positions)**

- GPU: NVIDIA RTX 4060 Laptop
- Per position: ~10-30 seconds (if key is there)
- Total worst case: 128 positions × 15 sec avg = ~30-60 minutes

**Actual performance depends on:**
- GPU model and CUDA cores
- Range size after division
- Whether the key is in an early or late position
- System load and temperature throttling

---

## Tips for Success

1. **Always use GPU** - It's 10-100x faster than CPU
2. **Choose dbit wisely** - See the [dbit guide](#choosing-the-right-dbit-value)
3. **Let it run** - Don't interrupt during a position search
4. **Save checkpoints** - Use `-wt` for frequent saves on long searches
5. **Monitor output** - Check `SearchX` and `ShiftedX` values to verify progress
6. **Test first** - Start with a known key to verify everything works

---

## Example Workflows

### Workflow 1: Unknown Position (Full Search)

```bash
# Full search from position 0 to 63
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 \
  -t 0 -gpu -dp 10
```

### Workflow 2: Suspected Position

```bash
# Start at position 0x30 (if you have a hunch)
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 \
  -pos 30 \
  -t 0 -gpu -dp 10
```

### Workflow 3: Distributed Search

Run different position ranges on different machines:

**Machine 1:**
```bash
./FractionKangaroo -pk ... -pke ... -pb ... -dbit 8 -pos 0 -t 0 -gpu -dp 10
# Searches positions 0x00-0xFF
```

**Machine 2:**
```bash
./FractionKangaroo -pk ... -pke ... -pb ... -dbit 8 -pos 80 -t 0 -gpu -dp 10
# Searches positions 0x80-0xFF
```

---

## Support

For issues, questions, or contributions:
- Open an issue on GitHub
- Check existing documentation in the repository
- Review `BUGFIX_SUMMARY.md` and `COLLISION_BUG_FIX.md` for technical details

---

## Credits

- **Pollard's Kangaroo Algorithm**: Original algorithm by John Pollard
- **Kangaroo-256**: NotATether's 256-bit implementation
- **FractionKangaroo**: Windows version by JeanLuc (PureBasic), Linux port and fixes by community

---

## License

[Specify your license here]

---

**Last Updated:** December 2025
