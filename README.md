# D.A PRODUCTION PUNCH — Felt & Edge

PUNCH is a JUCE audio effect for mono and stereo drums. The single bipolar macro reduces or emphasizes onsets. Double-click for neutral. The editor compares aligned peak histories. Positive settings can increase output peaks. The preset menu stores user settings in the application data directory. Host sessions store the macro and bypass.

## Build

Extract the ZIP and use this directory as the GitHub repository root, including .github/workflows. Install CMake 3.22+, Git and a native C++ toolchain. First configuration fetches JUCE 8.0.8. JUCE licensing terms apply to distribution.

Windows with Visual Studio 2022 Desktop development with C++:

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --target Punch_VST3

macOS with Xcode:

    cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
    cmake --build build --config Release --target Punch_AU

Bundles are under build/Punch_artefacts/Release/VST3 or AU. Install the VST3 bundle in the system Common Files/VST3 directory or the AU component in ~/Library/Audio/Plug-Ins/Components. The included GitHub Actions workflow packages both native builds. Signing and notarization require the distributor's credentials.

## Artwork

References/Refined contains the user-approved design. Assets contains independently generated felt, folded aluminium and machined cap compositions at 3× and 5×. Tools/Artwork.ps1 regenerates their original procedural textures using Windows PowerShell. Source/Punch.cpp implements the independently drawn scale, pointer, displays, labels and workflow controls. QA contains illustrative state and size renders from Tools/Previews.ps1. These offline renders approximate the native widgets. The editor draws real paired input/output peaks at runtime. No external fonts or commercial texture files are bundled.

## Verification

The source archive and artwork are prepared locally. Windows and macOS compilation, DAW loading and listening tests require native build hosts. The design reference is a generated raster; the independent production assembly uses procedural materials.
