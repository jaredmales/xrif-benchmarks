# Standalone XRIF benchmarks

## Scope and origin

Camera research, external codecs and figure regeneration evolve separately from library releases. Extract the runner, profiler, comparisons, experiments, automation, archived inputs to figures and associated research plans. Keep the production codecs, APIs, file format, regression tests and coverage with XRIF.

The last combined XRIF snapshot is `b7d90a057e1bc69d368b25f26cf2574920f31a36`. A path-filtered Git export of benchmarks, experiments and research notes retained 32 commits through `1cbf707`. Filtering changes commit IDs. Earlier measurements cite the original XRIF revisions. Historical commands describe their original builds. Use the current [README](../../../README.md) for new runs. Links to XRIF use the published extraction commit `ad9aebf` to preserve the implementation and format details used here. Verified the target files and section anchors against that snapshot. Only the development build examples assume adjacent checkouts.

## Design

1. Use installed XRIF by default and build the optional comparisons independently. In development, build a selected checkout, use its private kernels and optionally recompile the instrumented Hybrid object into the profiler. Keep library tests separate.
2. Keep the CSV v1 revision field specific to XRIF. Store the suite revision with the capabilities in the sweep record. Preserve the runner and shared library hashes for local edits.
3. Keep the verified camera inventory in the manifest. Move all local inputs and generated outputs separately from versioned code. Archived CSVs remain sufficient to render the reports.
4. Compare old and new builds before retiring the original paths. Run installed, development, minimal, Rice and k-bit tests. Recheck a fresh checkout after moving.

## Experiment compatibility

The archived one-bit trial inferred the plane stride from allocation capacity. With 8 × 4 × 65,537 samples the original test used 4,194,496 bytes for a 4,194,432-byte stream, shifting plane boundaries. Use the minimum reordered extent in the compatibility test and timed adapter, allowing capacity to exceed that extent. Keep the short-stride rejection and portable and AVX2 cross-decoding checks.

## Verification

All 38 original tests passed. Compared 45 cases across the old and standalone runners, including full PWFS1, 12-frame selections of PWFS2 and science, synthetic cases, one and four workers, native and experimental prediction, CFITSIO Rice and JPEG XL. All settings, input fingerprints, payload sizes and reconstruction results agreed. Captured the compressed buffer immediately before decode and compared every byte for the 39 XRIF cases. Experimental cases used the development build.

Regenerated 15 archive and 10 full-camera PNGs byte for byte. All seven pages of the combined PDF matched the saved report after Poppler rasterization at 80 dpi. No new performance conclusions were drawn. The remaining experiments and idle-machine timing work are in the [follow-up list](To-dos_as_of_2026-12-29.md).

The installed and development suites passed four and five tests respectively. The minimal installed build passed four with one handle, OpenMP, optional codecs and comparison dependencies disabled. Both Rice checks and all eleven k-bit tests passed. Repeated the k-bit tests with AddressSanitizer and UndefinedBehaviorSanitizer on the experimental code and exercised the full PWFS1 compatibility check. The Release comparison included CFITSIO, JPEG XL, zlib, Zstd and XZ. Blosc2 was unavailable.
