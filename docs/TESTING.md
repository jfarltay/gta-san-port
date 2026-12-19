# Testing and quality gates

## CI
GitHub Actions builds the debug APK on pushes and pull requests.

## Import validation
The importer now checks for the PC executable, the `data/`, `models/` and `audio/` folders, plus the essential `data/gta.dat` and `models/gta3.img` files. Relative required-file checks are case-insensitive to accept common Windows folder-name casing.

## Import tests (still required)
- Valid game data layout.
- Missing data/gta.dat or models/gta3.img is rejected without replacing existing valid data.
- ZIP path traversal is rejected.
- Corrupt and empty archives show a clear error.
- Large archives stream to disk rather than memory.

## Device QA
Test ARM64 devices with 4 GB and 8 GB RAM, storage pressure, thermal throttling, lifecycle interruptions and controller/touch input. Measure frame-time percentiles, memory, CPU/GPU load and temperature before tuning.

## Current limitations
The current launcher is a UI/bootstrap only. It does not yet import or validate game files, launch the game, or include a native renderer.
