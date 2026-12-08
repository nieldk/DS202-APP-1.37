# DS202 APP V1.37 source

Miniware DS202 oscilloscope APP source, release V1.37, as posted on the Miniware forum (`DS202.Source.V1.37.Release.zip`). The first commit is the zip content unchanged, except that `SE/DS202_APP.vtg` (a 3 MB SlickEdit tag cache) was left out.

There is no license file in the archive. Check the terms with Miniware before redistributing.

## Layout

- `ALL/Src`, `ALL/Inc`: application sources. `I2C.c` is new compared with APP 1.28.
- `ALL/ALL.ewp`, `ALL.icf`: IAR project and linker file.
- `ALL/Exe`: build outputs shipped in the zip. `A` hex files are for APP1 (default boot), `B` hex files for APP2 (hold Pause while powering on).
- `Libraries`: CMSIS, STM32F30x and USB device drivers.
- `ALL/Src/Ident.o`: prebuilt object that the project links.

## Related

- https://github.com/nieldk/DSO202: GCC build of APP 1.28 with the decoders and FFT.
