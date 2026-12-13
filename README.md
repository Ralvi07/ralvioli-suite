# Ralvioli Suite

Three native Windows tools for HP-GL plot files.

- **Merger** places, rotates, and combines files within a specified paper width.
- **Viewer** previews, rotates, and crops files.
- **Plotter** queues HP-GL files and prints them directly to an Algotex VEGA.

## Download

Download **Ralvioli-Suite-x86-Setup.exe** (32-bit) or **Ralvioli-Suite-x64-Setup.exe** (64-bit) from the [latest GitHub release](https://github.com/Ralvi07/ralvioli-suite/releases/latest). Both installers include Merger, Viewer, and Plotter.

For Windows XP x64 SP2, download **Ralvioli Suite XP x64 Setup.exe** from the [v1.1.6 release](https://github.com/Ralvi07/ralvioli-suite/releases/tag/v1.1.6).

## Build the installer from source

1. Clone this repository or extract the source ZIP from GitHub.
2. Install MSYS2. Open its **UCRT64** shell and run `pacman -S --needed mingw-w64-ucrt-x86_64-toolchain`.
3. Install Inno Setup 6.
4. Open Command Prompt in the source folder and run `BUILD_SUITE.bat`. The script builds all three 64-bit apps and packages them as `build\Ralvioli-Suite-x64-Setup.exe`.

For x86, set `MINGW_X86_BIN` to the bin directory of an i686 MinGW-w64 compiler with C++17 support and run `BUILD_SUITE.bat x86`. The output is `build\Ralvioli-Suite-x86-Setup.exe`.

Set `MSYS2_UCRT64_BIN` or `ISCC` if your x64 compiler or Inno Setup installation is in a custom location.

To build the XP x64 installer, use an x86_64 MinGW-w64 MSVCRT toolchain and Inno Setup 5.6.1 Unicode. Run `./BUILD_XP_X64.ps1 -ToolchainBin <toolchain-bin>` in PowerShell, then run `ISCC.exe /DXpSetup RalvioliSuite_installer.iss` with that Inno Setup compiler. The output is `build\Ralvioli Suite XP x64 Setup.exe`.

## Preview navigation

Drag with the middle mouse button at any zoom level. When zoomed in, hover over the arrows at the edges of the preview to pan. **Fit** restores the full drawing.

## Plotter

Direct VEGA printing uses the libusbK driver for USB device `135D:F001`. Suite Setup installs the `libusbK.dll` that matches the application architecture. Select **Install the Algotex VEGA USB driver** during setup to run the bundled driver wizard. For a portable build, place the matching DLL from `drivers/Algotex_USB_Plotter` next to Plotter. Rename `libusbK-x86.dll` to `libusbK.dll` for a 32-bit build.

Use **Connect** before printing. **Print auto** previews the queue in print order and prints it one file at a time. **Configuration** contains paper settings, print direction, calibration, history, and test patterns. **Shift(mm)** adjusts the return pass in bidirectional printing. Calibration rectangles can also be printed.

Setup installs `Ralvioli Plotter.ini` beside the executable and preserves an existing copy. Plotter uses that file first and falls back to `%LOCALAPPDATA%\Ralvioli Suite\Ralvioli Plotter.ini` when it is missing. For portable use, copy `RalvioliPlotter.ini` next to the executable as `Ralvioli Plotter.ini`.
