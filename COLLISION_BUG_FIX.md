# Collision Detection Bug Fix

## Date
December 4, 2025

## Summary
Fixed critical bug where FractionKangaroo misinterpreted Kangaroo-256's debug output as an error, causing it to discard valid solutions.

## The Bug

FractionKangaroo was scanning Kangaroo-256's stdout for the string "Collision detected" and treating it as an ERROR condition. When found, it would:
1. Set `collision_detected_` flag to true
2. Discard the solution and continue to the next position
3. Never check if Kangaroo actually found a valid private key

## Why This Was Wrong

Kangaroo-256 outputs `[DEBUG] Collision detected!` when a tame kangaroo and wild kangaroo meet in the hash table. This is **NORMAL BEHAVIOR** and indicates the algorithm is working correctly! This "collision" is actually HOW Pollard's Kangaroo algorithm finds solutions.

The debug message format is:
```
[DEBUG] Collision detected! e->kType=1 vs ent->kType=0
```

Where:
- `kType=0`: Wild kangaroo
- `kType=1`: Tame kangaroo

When they collide, Kangaroo computes the private key and writes it to the output file.

## The Fix

**Files Modified:**
- `src/FractionKangaroo.cpp`
- `src/FractionKangaroo.h`

**Changes:**

1. **Removed collision detection logic** from `ExecuteKangaroo()`:
   - Deleted the code that scanned stdout for "Collision detected"
   - Removed the `collision_detected_` flag from being set

2. **Removed collision check** from `RunKangarooAtPosition()`:
   - Deleted the check that would discard results when collision flag was set

3. **Removed collision check** from `Run()` main loop:
   - Deleted the code that would reset the collision flag and skip to next position

4. **Removed member variable**:
   - Deleted `bool collision_detected_` from `FractionKangaroo.h`

**The correct logic is simple:**
- If Kangaroo creates an output file with a "Priv:" line, it found a solution
- If no output file exists, Kangaroo didn't find anything in that range
- The presence of "[DEBUG] Collision detected!" is irrelevant - it's just diagnostic info

## Test Results

**Test Parameters:**
- Range: `800000000000000:fffffffffffffff`
- Public key: `0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d`
- Expected private key: `0xfc07a1825367bbe`
- Position: `0x3e` (62)

**Before Fix:**
```
Position : 0x3e
...
Kangaroo finished with exit code: 0
Solver reported a collision. Halting further positions.
Kangaroo reported a collision; discarding this run.
```
Result: Solution was DISCARDED even though Kangaroo found it!

**After Fix:**
```
Position : 0x3e
...
Kangaroo finished with exit code: 0

****************************
*** SOLUTION FOUND ***
KEY: 0x0000000000000000000000000000000000000000000000000fc07a1825367bbe
PUB: 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d
****************************
```
Result: ✅ **SUCCESS!** Private key found and verified!

## Root Cause Analysis

The bug was introduced because:
1. The developer saw "Collision detected" in Kangaroo's output
2. Assumed it meant an error or invalid state
3. Added code to detect and skip these "errors"

But actually:
- Collisions are REQUIRED for Pollard's Kangaroo to work
- The debug message is just informational
- Kangaroo still writes valid results to the output file

## Lesson Learned

When integrating external solvers:
- Don't parse debug/diagnostic messages as error indicators
- Use explicit success/failure signals (like output file existence)
- Verify assumptions about what constitutes an "error" vs "normal operation"

## Status

✅ **BUG FIXED** - FractionKangaroo now correctly finds and reports private keys!

All previous algorithm fixes remain valid:
- Per-position recomputation (Bug #1-#6)
- Correct use of divided range in formulas

The implementation is now fully functional.
