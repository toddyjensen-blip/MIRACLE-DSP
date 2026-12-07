# MIRACLE DSP 1.4.0 – unofficial Windows x64 port

Original: Stefan Schäfer (ESS76), AGPL-3.0-or-later.
https://github.com/swinnsbruck-afk/MIRACLE-DSP/releases/tag/v1.4.0

2026-12-07: Windows build configuration updated (MSVC UTF-8, no automatic plugin installation on Windows), corrected CI configuration and added x64 binary checks and pluginval level 5. DSP and UI sources are not changed by this patch.

Build using GitHub Actions, workflow "Windows build". If successful download the Windows artifact and corresponding source artifact. Copy the complete MIRACLE DSP.vst3 folder to C:\Program Files\Common Files\VST3, enable the VST3 system folder in Ableton Live and rescan. The standalone EXE is also included. A successful CI run is not an Ableton compatibility guarantee.

Local build: install Visual Studio 2022 with Desktop development with C++, CMake 3.22+ and Git. Clone JUCE 8.0.10 into JUCE, then run:
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_PATH=JUCE -DMIRACLE_COPY_PLUGIN=OFF
cmake --build build --config Release --target MiracleDSP_VST3 MiracleDSP_Standalone --parallel 2
```
Follow AGPL requirements when distributing modified binaries, including providing corresponding source.
