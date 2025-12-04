# Critical Bug Fixes Applied

This document summarizes the critical bug fixes applied to the FractionKangaroo implementation.

## Overview

The implementation had several critical bugs that caused incorrect position state management and corrupted checkpoint data. All bugs have been fixed using Option A (per-position recomputation) for maximum reliability and correctness.

## Bugs Fixed

### Bug #1: Initial Fraction State Incorrect ✓ FIXED
**Problem:** At position 0, `current_fraction_` was initialized to `fraction_point_` instead of infinity, causing position 0 to compute what position 1 should be.

**Fix:**
- Removed `current_fraction_` member variable entirely
- Recompute fraction offset fresh for each position in `RunKangarooAtPosition()`
- At position 0: explicitly use infinity point (no offset)
- At position p > 0: compute `fraction_offset = fraction_point_ * p`

**Location:** `src/FractionKangaroo.cpp:200-236`

### Bug #2: Position Advancement Logic Inverted ✓ FIXED
**Problem:** The iteration logic was backwards, creating an off-by-one error by subtracting the OLD fraction value before updating.

**Fix:** Eliminated incremental update logic entirely. Each position now independently recomputes its transformation from scratch.

**Location:** `src/FractionKangaroo.cpp:155-176` (main Run loop simplified)

### Bug #3: divided_pubkey_ Was Being Mutated ✓ FIXED
**Problem:** `divided_pubkey_` (which should remain constant = P_target/divisor) was being modified each iteration, corrupting the base value.

**Fix:**
- Made `divided_pubkey_` truly immutable after initialization
- Created fresh `search_pubkey` in each call to `RunKangarooAtPosition()`
- All per-position transformations computed from the immutable base values

**Location:** `src/FractionKangaroo.h:31`, `src/FractionKangaroo.cpp:215-224`

### Bug #4: Recovery Position Logic Mismatch ✓ FIXED
**Problem:** Fresh start with non-zero position used different computation than checkpoint recovery.

**Fix:**
- Unified both paths to use identical logic
- Both fresh start and recovery now simply set `current_position_`
- All state recomputed in `RunKangarooAtPosition()` consistently

**Location:** `src/FractionKangaroo.cpp:101-110`

### Bug #5: Checkpoint Saves Corrupted State ✓ FIXED
**Problem:** Checkpoints were saving mutated `divided_pubkey_` and `current_fraction_` values.

**Fix:**
- Simplified checkpoint to only save `current_position` and `config_fingerprint`
- All other state (divided_pubkey, fraction_point, subtraction_point) is recomputed from config on load
- Ensures checkpoint recovery always has consistent, correct state

**Location:**
- `src/Checkpoint.h:8-14`
- `src/Checkpoint.cpp:9-58`
- `src/FractionKangaroo.cpp:440-451`

### Bug #6: Redundant Collision Check ✓ FIXED
**Problem:** `collision_detected_` was checked twice with identical handling.

**Fix:** Removed duplicate check.

**Location:** `src/FractionKangaroo.cpp:267-270`

## Algorithm Correctness

The fixed algorithm now correctly implements the Windows FractionKangaroo transformation:

### Per-Position Computation (Implemented)

For each position `p`:

1. **Compute fraction offset:**
   - If `p == 0`: offset = infinity (identity element)
   - If `p > 0`: offset = `fraction_point * p` where `fraction_point = G/divisor`

2. **Compute search pubkey:**
   - `search_pubkey = divided_pubkey - offset`
   - Where `divided_pubkey = P_target/divisor` (constant)

3. **Compute shifted pubkey:**
   - `shifted_pubkey = search_pubkey + subtraction_point`
   - Where `subtraction_point = -(G * range_start)` (constant)

4. **Call Kangaroo solver:**
   - Kangaroo searches range `[0, width]` for `shifted_pubkey`
   - Returns solution `k`

5. **Reconstruct private key:**
   - `full_key = (k * divisor) + p + original_range_start`

### Immutable State Variables

The following are computed once during initialization and never modified:
- `divided_pubkey_` = `P_target / divisor`
- `fraction_point_` = `G / divisor`
- `subtraction_point_` = `-(G * original_range_start)`
- `divisor_`, `range_start_`, `range_end_`, `range_width_`

### Mutable State Variables

Only `current_position_` changes during iteration (simple increment).

## Verification

The implementation now:
1. ✓ Correctly handles position 0 with no fraction offset
2. ✓ Computes each position's transformation independently
3. ✓ Never mutates base values (divided_pubkey, fraction_point)
4. ✓ Uses consistent logic for fresh start and checkpoint recovery
5. ✓ Saves minimal, correct checkpoint data
6. ✓ Properly handles infinity points in all operations

## Testing

To test the fixes:

```bash
# Build
cd /home/vidura/FractionKangaroo/Kangaroo-256/fraction-kangaroo-linux
./build.sh

# Test with a known key
cd build
./FractionKangaroo -t 0 -gpu -dp 10 -dbit 6 \
  -pk 400000000 -pke 7ffffffff \
  -pb 02f9c2c584d76b756b03ef7209746c7aff38a3cb1f77c4048493c72450c61be1e7

# Test checkpoint save/resume
# Run, interrupt with Ctrl+C, then resume with:
./FractionKangaroo -t 0 -gpu -dp 10 -dbit 6 \
  -pk 400000000 -pke 7ffffffff \
  -pb 02f9c2c584d76b756b03ef7209746c7aff38a3cb1f77c4048493c72450c61be1e7 \
  -wl currentwork.txt
```

## Code Quality Improvements

Beyond bug fixes, the code is now:
- **Simpler:** Removed complex incremental state management
- **More reliable:** Each position independently verifiable
- **Easier to debug:** Clear computation steps for each position
- **Checkpoint-safe:** Minimal state prevents corruption
- **Maintainable:** Matches mathematical definition directly

## Files Modified

1. `src/FractionKangaroo.h` - Removed current_fraction_ member
2. `src/FractionKangaroo.cpp` - Complete algorithm rewrite
3. `src/Checkpoint.h` - Simplified checkpoint structure
4. `src/Checkpoint.cpp` - Updated save/load logic
5. `CMakeLists.txt` - Fixed tests directory check

## Performance Impact

The per-position recomputation approach adds negligible overhead:
- One point multiplication per position: `O(256)` operations
- Kangaroo solver per position: `O(2^(n/2))` operations where n = bit width
- Since Kangaroo dominates (typically runs for seconds/minutes), the recomputation is imperceptible

## Backward Compatibility

**Warning:** Old checkpoint files are incompatible with the fixed implementation due to the changed CheckpointData structure. Users must restart searches from position 0 after upgrading.
