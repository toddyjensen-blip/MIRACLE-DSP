# Experimental Mirage sample image import
Unofficial extension of MIRACLE DSP 1.4.0, AGPL-3.0-or-later. Main branch stays unchanged.
Select a standard HFE v1 MFM or 450560-byte IMG/EDM using LOAD Upper/Lower or drag/drop. Browse individual wavesamples via existing sound controls. No program import, multisampling, or disk writes. Original 8-bit unsigned PCM is mapped to float without peak normalization. A provisional 30 kHz/C3 rate/root is used; original tuning not recovered. Loop points are candidate positions from the disk; original loop enable flag is not yet verified. Choose FILE loop mode only if appropriate. HFE v2/v3 and nonstandard geometry unsupported. Empty/constant regions and duplicate identical regions in the same bank are skipped. Unverified on real images until tested.
Format references:
https://hxc2001.com/floppy_drive_emulator/HFE-file-format.html
https://github.com/marcel-licence/esp32_midi_sampler/discussions/90
https://fdutils.linux.lu/mailman3/hyperkitty/list/fdutils%40fdutils.linux.lu/thread/RWL3D4DSIWRWMND5JH7DH6I3FKTM4M6Q/

## Experimental Windows shutdown fix
2026-12-07: explicit editor file chooser cancellation, safe callback lifetime, JUCE non-native file chooser on Windows, release of engine voices and bank references when processing stops, and synchronized retired-bank cleanup. No change to the disk parser or active DSP. Intended to address a reported Cantabile exit hang; root cause and actual Cantabile compatibility are not yet confirmed.
