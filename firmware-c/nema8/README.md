# NEMA8 dual-USB-C firmware

Native C for ShiboSoftwareDev's [v1.0.63 NEMA8 controller](https://tscircuit.com/ShiboSoftwareDev/nema8-20mm-dual-usbc-stepper-controller?version=1.0.63#pcb), using the CH32X035F8U6 and TMC2209. The DATA port powers the logic and carries USB CDC. PWR carries the separate USB-PD supply for the motor.

## Build and flash

From the repository root, with bare-metal RISC-V GCC, newlib headers, and GNU make installed:

```sh
git submodule update --init firmware-c/nema8/vendor/ch32fun
make -C firmware-c/nema8
```

The build produces `firmware-c/nema8/nema8.bin`. On systems that install newlib headers outside the compiler search path, pass `NEWLIB=/path/to/newlib/include` to make.

For the first install or recovery, disconnect PWR and the motor. Hold BOOT while connecting DATA to the host. Run `wchisp info` and confirm CH32X035F8U6, then run `wchisp flash firmware-c/nema8/nema8.bin`. The programmer verifies the flash before resetting the chip.

For subsequent updates, disconnect PWR, leave DATA connected, and close the browser's serial connection. With host Python and pyserial installed, use:

```sh
python3 firmware-c/nema8/flash.py firmware-c/nema8/nema8.bin
```

The script requests ROM boot over USB CDC, waits for the WCH device, and uses `wchisp` to flash and verify. The Firmware page can also request WCH boot for a manual `wchisp` flash. Starting in v1.0.20, software boot checks that VM is below 2 V, both PWR CC lines are detached and the PD state is idle with no source profiles. Some boards read around 1.5 V on DATA alone. Use BOOT if an older version refuses to restart.

## Motorcontrol

In Motorcontrol, use Auto Detect and select NEMA8 TMC2209. The board speaks the Motors app's protocol 3 and uses the regular motor card for Jog, Step, Spin, speed, ramp, microstepping, hold, keyboard bindings, motor voltage and temperature. Full, half, quarter and eighth increments group one or more hardware microsteps. Position is counted from emitted STEP pulses.

The PWR port needs a fixed-voltage USB-PD source. The app defaults to 9 V and offers 15 V when selected in settings. Before enabling the bridge, firmware requires a completed contract and an in-range VM reading from PA7, a valid temperature below 60 °C, an active USB heartbeat, and verification of the TMC2209 current-setting write. It disables the bridge on invalid temperature, a reading of 75 °C or higher, VM loss, lease expiry, or Stop. TMP102 provides the temperature. The status LED can identify the board. The app's display name is saved in the browser.

The LED is yellow while waiting for motor power, green when ready or holding, blue during motion and braking, red on a fault, and flashes white during identification. The motor card mirrors this LED. Blue indicates commanded motion. The step count does not measure shaft rotation.

The controller uses SpreadCycle with the board's external sense resistors, analog VREF limit, and grounded MS1/MS2 pins. It verifies GCONF and both writes via IFCNT, then reads IOIN after asserting ENN and before sending the first STEP. An unexpected ENN, DIAG, STEP or DIR level cancels the move.

### Checking the driver

When idle with motor power ready, send `{"cmd":"driver_status","id":1}` over CDC. The reply includes CRC-checked GCONF, GSTAT, IFCNT, IOIN, MSCNT, CHOPCONF and DRV_STATUS values, the last start's IOIN, and a raw 14-bit MT6701 reading (`-1` if unavailable). Encoder readings require a properly aligned shaft magnet to be meaningful. The probe does not energize the motor.

At 1/8 microstepping, each STEP changes MSCNT by 32 modulo 1024. Compare before and after a move that isn't a multiple of four full steps. A change confirms the driver's electrical sequence. During a slow finite move of at most 64 pulses per second, the same command can sample DRV_STATUS in a gap of at least 10 ms. Open-load flags are most useful during slow movement and can be misleading at standstill. See the [TMC2209 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/TMC2209_datasheet_rev1.09.pdf) for register definitions.

For initial hardware bring-up, check for a VM-to-GND short with power disconnected. Follow the board's `A+`, `A−`, `B+`, and `B−` labels for the motor harness. On v1.0.63 these are J_MOTOR supplier pins 4, 3, 2 and 1. Connect the motor with both supplies off.

| Signal | MCU pin |
| --- | --- |
| TMC2209 STEP, DIR | PB11, PA1 |
| TMC2209 ENN, STDBY | PB12, PA4 |
| TMC2209 PDN_UART (address 0) | PA3 |
| USB data D−, D+ | PC16, PC17 |
| PWR USB-PD CC1, CC2 and protected VM sensing | PC14, PC15 and PA7 |
| TMP102 software I²C SCL, SDA | PA5, PB1 |
| Status LED | PA2 |
