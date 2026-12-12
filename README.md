# PowerVR Rogue kernel driver

Imagination Technologies' PowerVR Rogue DDK kernel driver, release
24.2@6620798, for the PowerVR GE8320 (BVNC 22.87.104.18) of the MediaTek
MT6765, on the Android Common Kernel.

The driver comes from the MediaTek Android 15 BSP
(`vendor/mediatek/kernel_modules/gpu/gpu_rgx/m24.2ED6620798`). It must stay
at the release of the userspace driver and the firmware it runs with.

## Licences

- Imagination's code: dual MIT (`MIT-COPYING`) or GPL-2.0 (`GPL-COPYING`),
  as stated in each file.
- `services/system/rogue/mt6765`: the system layer for the MT6765, dual
  GPL-2.0 or MIT.
- `include/config_kernel.h`: MediaTek's build options, GPL-2.0.

## Build

The driver builds as an external module (`Kbuild`, `Makefile`). The build
options are in `include/config_kernel.h`. With Kleaf, a device declares a
`kernel_module` with `//vendor/imagination/rogue:sources` and
`//vendor/imagination/rogue:Makefile`.

## Devicetree

The driver binds to `mediatek,mt6765-gpu`:

- `reg`: the GPU registers, then MFGCFG;
- `interrupts`: the GPU interrupt;
- `clocks`, `clock-names`: `mux` (the MFG clock mux), `main` (the MFGPLL
  output it runs from) and `sub` (the 26 MHz clock it parks on while the
  MFGPLL changes);
- `power-domains`: the MFG_CORE0 domain;
- `vcore-supply`: Vcore, through DVFSRC;
- `operating-points-v2`: the GPU operating points, with `opp-supported-hw`
  set by speed bin;
- `nvmem-cells`, `nvmem-cell-names = "speed-bin"`: the speed bin, as
  `1 << segment`.

The firmware is loaded as `rgx.fw.22.87.104.18` and `rgx.sh.22.87.104.18`.
