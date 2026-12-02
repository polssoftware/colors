# Colors v1.0.0

Colors is a Windows x64 VST3 audio effect from polS Software. Pick one of 50 colors and turn Intensity to bring in its effect chain. Colors opens on Purple at 0%. The power button bypasses the effect and preserves both settings.

Open the **Make it sound** menu and hover over a color to preview its effect chain under the knob. Use the arrows beside the dropdown to cycle through presets. The knob's highlight sweeps along the filled arc, growing brighter and faster as intensity increases. Drag the bottom-right corner to resize the interface.

## Install

1. Copy the entire `Colors.vst3` from the release package folder to `C:\Program Files\Common Files\VST3\`. Keep the internal `Contents` folder intact.
2. Rescan VST3 plug-ins in your DAW and find **Colors** by **polS Software** in the audio effects list.
3. Insert it on a vocal, instrument, drum track, bus, or mix.

Colors uses matching mono or stereo input and output at 44.1–192 kHz. It exposes Color, Intensity, and Bypass for host automation and project recall. The dry signal has zero added latency. Wet layers can include intentional delays. The power control fades to dry before suspending processing.

The 50-preset list changes the normalized Color automation mapping. Review Color automation lanes created with earlier builds after updating.

## Build from source

Install Git, CMake 3.22 or later, and Visual Studio 2022 with **Desktop development with C++** and a Windows SDK. Open a terminal in this source folder and run:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCOLORS_BUILD_TESTS=ON
cmake --build build --config Release --target Colors_VST3 Colors_Smoke
ctest --test-dir build -C Release --output-on-failure
```

CMake fetches JUCE 8.0.12. For an offline build, add `-DJUCE_DIR=C:/path/to/JUCE` to the configure command. Copy the complete bundle from `build/Colors_artefacts/Release/VST3/Colors.vst3` into your VST3 folder. Review the applicable JUCE license before redistributing a build.

## Source layout

- `Plugin.cpp` implements the processor, parameter state, transitions, and editor.
- `Dsp.h` contains the effect chains and reusable delay and reverb processing.
- `SmokeTest.cpp` exercises mono and stereo processing, preset differences, transitions, state recall, and editor construction.



