# NEMA8 dual-USB-C bench firmware

Native C for ShiboSoftwareDev's dual-USB-C NEMA8 controller. The [v1.0.63 PCB netlist](https://tscircuit.com/ShiboSoftwareDev/nema8-20mm-dual-usbc-stepper-controller?version=1.0.63#pcb) matches the USB and motor-control pin assignments below. The DATA connector supplies logic power and carries USB CDC serial. The separate PWR/PD connector supplies the TMC2209 motor rail at the USB source's default 5 V. This firmware leaves USB PD negotiation disabled.

## Build and flash

From the repository root, with a bare-metal RISC-V GCC toolchain, newlib headers, and GNU make installed:

```sh
git submodule update --init firmware-c/nema8/vendor/ch32fun
cd firmware-c/nema8
make
```

The build produces `nema8.bin`. On systems that install newlib headers outside the compiler search path, pass `NEWLIB=/path/to/newlib/include` to make.

1. Disconnect both USB ports and the motor. Hold BOOT while connecting DATA to the host with a USB data cable, then release it.
2. Run `wchisp info` and confirm the chip is a CH32X035F8U6. Run `wchisp flash nema8.bin`. The tool verifies the flash contents and resets the chip.
3. Open the new USB serial port in a terminal with line endings enabled. Send `status` and expect `nema8 idle`.

## Jog the motor

Check for a VM-to-GND short on the unpowered board before using PWR/PD. Connect the motor with both supplies off. Follow the board's `A+`, `A−`, `B+`, and `B−` phase labels. On v1.0.63 these are J_MOTOR supplier pins 4, 3, 2, and 1, respectively. Reconnect DATA normally, then attach a current-limited 5 V source to PWR/PD for initial bring-up.

| Command | Behavior |
| --- | --- |
| `status` | Reports idle or moving |
| `forward`, `reverse` | Send 400 STEP pulses at 400 pulses/s, then disable the bridge |
| `stop` | Cancel the jog and disable the bridge immediately upon processing |

Commands end with CR or LF. Motion starts only on an explicit jog. Each jog checks that the driver's UART write counter advances after setting IRUN to 9 and IHOLD to 2. With 0.33 Ω sense resistors and the board's analog reference divider, the nominal run current is approximately 0.19 A RMS per phase. “driver unavailable” means the UART exchange failed. Check PWR/PD and the PA3 single-wire connection. A successful jog command confirms driver communication. Observe the shaft to confirm rotation.

| Signal | MCU pin |
| --- | --- |
| TMC2209 STEP, DIR | PB11, PA1 |
| TMC2209 ENN, STDBY | PB12, PA4 |
| TMC2209 PDN_UART (address 0) | PA3 |
| USB D−, D+ | PC16, PC17 |
