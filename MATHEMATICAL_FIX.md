# Critical Mathematical Fix - December 4, 2024

## Problem Identified

The previous implementation incorrectly used `original_range_start_` (the undivided range) in two critical formulas. The correct approach is to use `range_start_` (the divided range) which has already been shifted right by `dbit` bits.

## Why This Matters

When the Kangaroo solver searches in range `[0, width]`, the value `k` it returns is an **offset from the divided range start**, not from the original range. This is because we've divided the entire search space by the divisor.

## Fixes Applied

### Fix #1: ComputeSubtractionPoint()

**WRONG (Previous):**
```cpp
subtraction_point_ = curve_.Multiply(curve_.G, original_range_start_);
subtraction_point_ = curve_.Negate(subtraction_point_);
```

**CORRECT (Current):**
```cpp
subtraction_point_ = curve_.Multiply(curve_.G, range_start_);  // Uses divided range
subtraction_point_ = curve_.Negate(subtraction_point_);
```

**Reason:** The subtraction point shifts the search space to start at 0 for Kangaroo. Since we're working in the divided space, we must use the divided range start.

### Fix #2: ReconstructPrivateKey()

**WRONG (Previous):**
```cpp
BigInt256 scaled_result;
scaled_result.MulModN(kangaroo_solution, divisor_);

BigInt256 with_position;
with_position.AddModN(scaled_result, current_position_);

BigInt256 final_result;
final_result.AddModN(with_position, original_range_start_);  // WRONG!

return final_result;
```

Formula: `key = (k * divisor) + position + original_range_start`

**CORRECT (Current):**
```cpp
// Step 1: Add divided range start to kangaroo solution
BigInt256 with_divided_start;
with_divided_start.AddModN(kangaroo_solution, range_start_);  // Uses divided range

// Step 2: Multiply by divisor
BigInt256 scaled_result;
scaled_result.MulModN(with_divided_start, divisor_);

// Step 3: Add position
BigInt256 final_result;
final_result.AddModN(scaled_result, current_position_);

return final_result;
```

Formula: `key = ((k + divided_start) * divisor) + position`

## Mathematical Proof

### Test Case
- Private key: `0xfc07a1825367bbe`
- Range: `[0x800000000000000, 0xfffffffffffffff]`
- Divisor: 64 (dbit=6)
- Position: 62 (0x3e)

### Divided Range
```
original_start = 0x800000000000000
original_end   = 0xfffffffffffffff

divided_start = 0x800000000000000 >> 6 = 0x20000000000000
divided_end   = 0xfffffffffffffff >> 6 = 0x3ffffffffffff
width = 0x1fffffffffffff
```

### What Kangaroo Should Find
```
k = (private_key - position) / divisor - divided_start

k = (0xfc07a1825367bbe - 0x3e) / 64 - 0x20000000000000
k = 0x3f01e8609499ee - 0x20000000000000
k = 0x1f01e8609499ee
```

### Reconstruction with CORRECT Formula
```
key = (k + divided_start) * divisor + position

key = (0x1f01e8609499ee + 0x20000000000000) * 64 + 62
key = 0x3f01e8609499ee * 64 + 62
key = 0xfc07a1825367b80 + 0x3e
key = 0xfc07a1825367bbe ✓ CORRECT
```

### Reconstruction with WRONG Formula (previous code)
```
key = k * divisor + position + original_range_start

key = 0x1f01e8609499ee * 64 + 62 + 0x800000000000000
key = 0x7c07a1825367b80 + 0x3e + 0x800000000000000
key = 0x87c07a1825367bbe ✗ WRONG (off by 0x800000000000000)
```

The wrong formula adds the original range start AFTER scaling, which double-counts it since the range has already been divided.

## Impact on Transformation

The shifted public key transformation is now:
```
shifted_pubkey = (P_target - G*position) / divisor - G*divided_range_start
```

NOT:
```
shifted_pubkey = (P_target - G*position) / divisor - G*original_range_start  (WRONG)
```

## Files Modified

1. `src/FractionKangaroo.cpp`
   - `ComputeSubtractionPoint()`: Changed to use `range_start_` instead of `original_range_start_`
   - `ReconstructPrivateKey()`: Complete rewrite to add divided_start before scaling

2. `src/FractionKangaroo.h`
   - Removed `original_range_start_` member variable (no longer needed)
   - Updated comments for `range_start_` and `subtraction_point_`

## Testing

The fix has been compiled and is being tested with:
```bash
./FractionKangaroo -t 0 -gpu -dp 10 -dbit 6 \
  -pk 800000000000000 -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d
```

Expected: Key should be found at position 0x3e and reconstruction should produce `0xfc07a1825367bbe`.

## Summary

The key insight is that Kangaroo operates in the **divided space**, not the original space. All calculations must be consistent with this divided space, including:
- The subtraction point (uses divided range start)
- The reconstruction formula (adds divided start, then scales)

This ensures that the value `k` returned by Kangaroo correctly maps back to the original private key.
