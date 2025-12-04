# FractionKangaroo Quick Reference

One-page command reference for quick access.

---

## 🚀 Quick Start Command

```bash
./FractionKangaroo \
  -pk <START_HEX> \
  -pke <END_HEX> \
  -pb <PUBKEY_HEX> \
  -dbit 6 \
  -t 0 -gpu -dp 10
```

---

## 📋 Parameter Quick Reference

| Short | Description | Example | Required |
|-------|-------------|---------|----------|
| `-pk` | Range start (hex) | `800000000000000` | ✅ |
| `-pke` | Range end (hex) | `fffffffffffffff` | ✅ |
| `-pb` | Public key (hex) | `0348e843...` | ✅ |
| `-dbit` | Divisor bits | `6` | ⭐ |
| `-pos` | Start position | `0` or `3e` | ❌ |
| `-dp` | DP bits | `10` | ⭐ |
| `-t` | CPU threads | `0` | ⭐ |
| `-gpu` | Enable GPU | flag | ⭐ |
| `-wl` | Load checkpoint | `currentwork.txt` | ❌ |
| `-wt` | Save interval (sec) | `180` | ❌ |

✅ = Required
⭐ = Highly recommended
❌ = Optional

---

## 🎯 dbit Selection (Critical!)

| Range Bits | Use dbit | Positions | Example Range |
|------------|----------|-----------|---------------|
| 40-50 | 5-6 | 32-64 | 2^40 to 2^50 |
| 51-60 | 6-7 | 64-128 | 2^53 to 2^60 |
| 61-70 | 7-9 | 128-512 | 2^63 to 2^70 |

**Formula:**
```
Range bits ≈ log2(range_end - range_start)
Positions = 2^dbit
Divided range ≈ original_range / 2^dbit
```

**Target:** Divided range should be 2^48 to 2^55 for optimal Kangaroo performance.

---

## 💻 Common Commands

### Test with Known Key
```bash
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 -pos 3e -t 0 -gpu -dp 10
```
Expected: Finds key `0xfc07a1825367bbe` at position 0x3e in ~15 seconds

### Full Search (Unknown Position)
```bash
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 -t 0 -gpu -dp 10
```
Searches all 64 positions (0x00 to 0x3F)

### Resume from Checkpoint
```bash
./FractionKangaroo \
  -pk 800000000000000 \
  -pke fffffffffffffff \
  -pb 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d \
  -dbit 6 -wl currentwork.txt \
  -t 0 -gpu -dp 10
```

### Custom Checkpoint Interval
```bash
./FractionKangaroo \
  -pk ... -pke ... -pb ... \
  -dbit 6 -wt 60 -t 0 -gpu -dp 10
```
Saves every 60 seconds (default is 180)

### Specific GPU Device
```bash
./FractionKangaroo \
  -pk ... -pke ... -pb ... \
  -dbit 6 -gpu -gpuid 1 -t 0 -dp 10
```

---

## 🔧 Build Commands

### Initial Build
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Rebuild After Changes
```bash
cd build
make
```

### Clean Build
```bash
rm -rf build
mkdir build && cd build
cmake ..
make -j$(nproc)
```

---

## 📊 Reading Output

### Success Output
```
****************************
*** SOLUTION FOUND ***
KEY: 0x0000000000000000000000000000000000000000000000000fc07a1825367bbe
PUB: 0348e843dc5b1bd246e6309b4924b81543d02b16c8083df973a89ce2c7eb89a10d
****************************
```

### Normal Progress
```
----------------------------------
Position : 000000000000000000000000000000000000000000000000000000000000003e
SearchX  : 779a1bf885e4b1e18882791f1ef3e6fadcd8beb7ffa72fbac5a93751337e8d38
ShiftedX : 328c336200e7dfe76ec51f6874e19939e27d4f72398b305660f5374afca00879
Running Kangaroo...
Kangaroo finished with exit code: 0
```

### Key Not in Position (Normal)
```
Kangaroo did not find key in this range
```
→ Continues to next position automatically

---

## 🗂️ Output Files

| File | Description | Keep? |
|------|-------------|-------|
| `win.txt` | Found private keys | ✅ YES |
| `currentwork.txt` | Checkpoint save | ✅ YES |
| `inkangaroo.txt` | Temp Kangaroo input | ❌ Auto-generated |
| `kangaroo_result.txt` | Temp Kangaroo output | ❌ Auto-generated |
| `kangaroo_stdout.txt` | Kangaroo console log | ❌ Auto-generated |

---

## ⚡ Performance Tips

1. **Always use GPU** (`-gpu` flag)
   - 10-100x faster than CPU

2. **Choose correct dbit**
   - Too low = Kangaroo too slow
   - Too high = Too many positions
   - Sweet spot: divided range is 2^48 to 2^55

3. **Optimize DP bits** (`-dp`)
   - Lower (8-9) = More RAM, faster
   - Higher (12-14) = Less RAM, slightly slower
   - Auto (omit `-dp`) = Usually good

4. **Save checkpoints frequently** (`-wt 60`)
   - For long searches (>1 hour)
   - Prevents loss of progress

5. **Monitor GPU temperature**
   ```bash
   watch -n 1 nvidia-smi
   ```

---

## 🐛 Quick Troubleshooting

| Issue | Solution |
|-------|----------|
| "Cannot find Kangaroo-256" | Update path in `src/Config.h` |
| "GPU not detected" | Check `nvidia-smi`, install CUDA |
| "Range start cannot be zero" | Use non-zero start (e.g., `0x1000000`) |
| Very slow | Use `-gpu`, check dbit value |
| Out of memory | Increase `-dp` value (e.g., `-dp 12`) |
| Key not found | Check range contains key, check pubkey |

---

## 📐 Calculating Range Bits

### Python Method
```python
import math
start = 0x800000000000000
end = 0xfffffffffffffff
width = end - start
bits = math.log2(width)
print(f"Range width: {width:x}")
print(f"Bits: {bits:.1f}")
print(f"Recommended dbit: {int(bits) - 50}")  # Target ~2^50 divided range
```

### Manual Method
```
Range: 0x800000000000000 to 0xfffffffffffffff
Width: 0x7ffffffffffffff
Hex digits: 15 → roughly 15 * 4 = 60 bits
Recommended dbit: 60 - 50 = 10 → use 7-8 for safety
```

---

## 🎯 Configuration Checklist

Before using:
- [ ] Built successfully (`make`)
- [ ] Kangaroo-256 binary accessible
- [ ] GPU detected (`nvidia-smi`)
- [ ] Test with known key works
- [ ] Correct dbit calculated
- [ ] Range and pubkey verified

---

## 📞 Help Resources

- Full Guide: [HOW_TO_USE.md](HOW_TO_USE.md)
- Bug Fixes: [COLLISION_BUG_FIX.md](COLLISION_BUG_FIX.md)
- Algorithm: [BUGFIX_SUMMARY.md](BUGFIX_SUMMARY.md)
- GitHub Issues: Report problems
- Test Command: Use known key first

---

**Quick tip:** Start with the test command to verify everything works, then move to your actual search!

*Last updated: December 2025*
