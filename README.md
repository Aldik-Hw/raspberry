
## My personalised tasks
- **HQDEC** (image file format)
- **MEDIAN** (3x3 median filter)
- **COMP** (compare two images)

## Build
```bash
make
```

## Run
This version expects **three** filenames (because of **COMP**):
```bash
./process reference.hqdec input.hqdec output.hqdec
```

- `reference.hqdec` : image to compare against (COMP)
- `input.hqdec`     : image to process (MEDIAN is applied to this)
- `output.hqdec`    : written in HQDEC format

The program prints the COMP report to **stdout**, e.g.:
```
Identical pixels: N (P%)
Different pixels: M (Q%)
Total pixels: T
```
