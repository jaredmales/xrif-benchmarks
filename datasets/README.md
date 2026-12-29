# Camera inputs

Place the three local FITS files listed in [manifest.json](manifest.json) in `datasets/data/` or pass `--data DIR` to the sweep. No benchmark downloads or distributes recordings. Synthetic runs and archive plots need no camera files.

The manifest names the full cubes in report order. Each has depth one. The three original FITS headers use BITPIX 16, BSCALE 1 and BZERO 32768. The benchmark checks geometry and FNV-1a 64 over the decoded, little-endian 16-bit sample bytes. This identifies the pixel selection independently of FITS headers, padding and filenames. The full-camera presets reject a mismatched cube. Use a custom matrix for a subset or a different recording.

Keep the original identifiers stable for archived measurements. When adding new recordings, include the instrument, frame rate, exposure, gain and observing conditions when known. The original files do not give reliable values for all of these. Review the fixed camera panels, expected case counts and archive tests before extending the preset.
