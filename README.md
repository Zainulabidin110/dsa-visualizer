# DSA Visualizer

A C++ / SFML application that visualizes sorting algorithms (Bubble, Selection, Insertion, Quick Sort) side by side, comparing their theoretical time complexities against real, empirical execution behaviour. Also includes a Radix Sort + Queue visualizer.

## Features
- **Sorting Race** — all 4 algorithms sort the same array simultaneously so you can compare them live.
- **Step-by-Step Mode** — manually step through an algorithm (or auto-play) to see each comparison and swap.
- **Radix Sort + Queue Visualizer** — watch digit-based bucket distribution and collection.
- **Best / Worst / Average case** input generation to see how each algorithm behaves differently.
- Simple audio feedback (Windows Beep API) on swaps and completion.

## Requirements
- Windows
- Visual Studio 2022 (or newer) with the "Desktop development with C++" workload
- [vcpkg](https://github.com/microsoft/vcpkg) for installing SFML

## Setup & Build

1. **Install vcpkg** (skip if you already have it):
   ```
   git clone https://github.com/microsoft/vcpkg
   cd vcpkg
   .\bootstrap-vcpkg.bat
   .\vcpkg integrate install
   ```

2. **Install SFML** (version 3.x):
   ```
   .\vcpkg install sfml:x64-windows
   ```

3. **Open the project**
   - Open `.sln` file in Visual Studio, **or**
   - Open the project folder directly in Visual Studio ("Open Folder") if no `.sln` is present.

4. Make sure the project is set to link against SFML (vcpkg's `integrate install` usually makes this automatic once vcpkg is set up).

5. Build and run (F5). The window should open directly into the DSA Visualizer.

## Notes
- The app uses `C:/Windows/Fonts/arial.ttf` for text rendering — this comes preinstalled on Windows, so no extra font files are needed.
- Sound uses the built-in Windows `Beep()` API, so no `sfml-audio` component is required.

## Project Structure
```
main.cpp   -- entire application source
```

## License
No license added yet.
