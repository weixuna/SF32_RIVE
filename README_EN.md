# SF32_RIVE

`SF32_RIVE` is an SF32-based LVGL v8 demo project that integrates Rive animation playback through ThorVG.

This project is intended as a practical embedded reference for:

- loading `.riv` assets on SF32 devices
- rendering Rive content inside an LVGL-based application
- using SF32-specific memory adaptations such as PSRAM-backed allocation
- testing custom Rive assets on real hardware

## Project Layout

- `project/`
  Board-specific build configuration and generated build output
- `src/`
  SF32 demo sources, LVGL integration, Rive asset loader, and local porting code
- `rive-thorvg/`
  submodule,use `git clone --recurse-submodules <repository>` download 

## Third-Party Dependency

This project includes a locally modified copy of the following upstream repository:

- Upstream repository: `https://github.com/xseignard/rive-thorvg`

## Local Integration Notes

The bundled `rive-thorvg` copy contains SF32-oriented changes, including:

- build fixes needed for this toolchain/environment
- PSRAM-backed allocation support for Rive/ThorVG runtime memory
- LVGL adapter integration used by this project
- local rendering and memory handling adjustments used during SF32 bring-up

## Build

Board projects in the `project/` directory can be built by selecting the target board with `scons`.

❗NOTE: Current SDK VERSION 2.4.4!

Example:

- `scons --board=sf32lb52_osptek_hcpu`

Generated output will be placed under the corresponding build directory in `project/`.

## Flashing

After building, use the generated download script in the build directory.

For example:

- `download.bat`
- `uart_download.bat`

The exact available script depends on the selected board and download method.

## Reference

- SiFli SDK Quick Start Guide:  
  `https://docs.sifli.com/projects/sdk/latest/sf32lb52x/quickstart/index.html`
