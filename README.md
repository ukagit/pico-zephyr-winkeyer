# HamLab · pico-zephyr-winkeyer

**A paddle keyer, a USB CW interface and a practice oscillator on one Raspberry Pi Pico.**

DL2DBG · Firmware 1.0.0 · Original RP2040 Pico · Zephyr · Native USB · No wireless connection required

[Deutsche Anleitung](README.de.md) · [Firmware releases](https://github.com/ukagit/pico-zephyr-winkeyer/releases) · [Build from source](#build) · [Bench notes](#bench) · [Apache-2.0](LICENSE)

Start with a bare Pico. Send **TEST** from a terminal and watch the onboard LED. Add a paddle and a piezo to practise away from the computer. Add the OLED to see what you keyed, or use the filtered sine output for a softer sidetone. All four builds run the same UF2.

![Reference wiring with OLED, command button, audio filter and isolated KEY output](docs/keyer_shematic.webp)

> The drawings show the prototype. The PC817 input LED needs a suitable series resistor omitted from the drawing. The optional second isolator for PTT is also omitted. Verify the radio's input ratings and polarity before connecting it. Never wire a radio keying voltage directly to a GPIO.

![HamLab Pico WinKeyer](docs/hardware1.jpeg)

![HamLab Pico WinKeyer Hardware](docs/hardware2.jpeg)

## 1 · Getting on the air

### Choose the hardware you need

| Stage | Add | What you can do |
|---|---|---|
| 1 · USB | Pico and USB data cable | Send CW text using a WinKey client or the diagnostic shell. Watch the onboard LED with TX disabled. |
| 2 · Paddle | Paddle, passive piezo and one pushbutton | Operate in Iambic A or B, change speed and enter commands in Morse. Use standalone power for practice. |
| 3 · Display | 128 × 64 I²C OLED | Read speed, TX enable, interface and locally decoded paddle text. |
| 4 · Sine | External low-pass filter on GP10 | Set the level and the attack and release of the local sidetone. |

The radio interface is independent of these stages. The reference build uses PC817 optocouplers on KEY and PTT. For a first test, **leave the radio disconnected**.

### Install the UF2

1. Download the Pico UF2 asset from [Releases](https://github.com/ukagit/pico-zephyr-winkeyer/releases). GitHub's automatic source archives contain source code. If there is no UF2 asset, use the [build instructions](#build).
2. Unplug the original **Raspberry Pi Pico, RP2040, 2 MiB flash**. Hold BOOTSEL while plugging in the USB data cable. Release BOOTSEL.
3. Copy the UF2 to **RPI-RP2**. The drive disappears as the Pico restarts.
4. Leave the paddle and command button released to see the greeting. TX starts **OFF**. Check the version with `cw status`.

This target uses the original Pico's onboard LED and internal VBUS sensing. Other boards, including Pico W and Pico 2, have not been qualified for this image.

### Two USB ports, one cable

The first CDC-ACM port carries WinKey traffic or DTR/RTS. The second runs the Zephyr shell. Linux device numbers can change. Identify the ports with `ls -l /dev/serial/by-id/`. The examples assume the shell is on ACM1 and the keyer is on ACM0. The optional aliases `/dev/hamlab-debug` and `/dev/hamlab-keyer` require local udev rules.

**Optional Linux aliases** · Install the [udev rules](tools/99-hamlab-winkeyer.rules) once from the project directory. They leave device permissions unchanged.

```bash
sudo install -m 0644 tools/99-hamlab-winkeyer.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

Reconnect the idle Pico and run `ls -l /dev/hamlab-*`. Use the short aliases only with one keyer connected. With multiple boards, select `/dev/hamlab-keyer-<serial>` and `/dev/hamlab-debug-<serial>` with matching serial numbers. To open the shell without aliases, adjust the device number in this example.

```bash
picocom -b 115200 /dev/ttyACM1
```

Press Enter. At the `uart:~$` prompt, type one command per line. Start with `cw help`. The command name `cw` requires a subcommand.

```text
cw help
cw status
cw speed 18
cw tone 700
cw send "TEST"
```

At 18 WPM, the LED should show a dash, a dot, three dots and a dash. Use Ctrl+A followed by Ctrl+X to leave picocom.

### One button and a paddle

Tap and release the button to adjust speed. DIT decreases it, DAH increases it. Release between steps. Tap again to leave. For a command, hold the button until **CMD** appears after about 600 ms. Release, key one letter and wait for the character gap. Commands time out after ten seconds without input. Enter the menu while the PC is idle. Incoming WinKey text is discarded in the menu.

| Command | Action |
|---|---|
| **I** · `..` | Toggle TX enable. Check its current state before toggling. TX is never saved. |
| **T** · `-` | Local tune with TX enabled. DAH starts, DIT stops, button exits. Five-second limit. |
| **O** · `---` | Toggle the audio master, including command confirmations and the GP10 carrier. |
| **V** · `...-` | Volume, 0–30. With both outputs selected, adjustment changes both. |
| **X** · `-..-` | Exit command mode. |
| W / F | Speed 10–50 WPM / pitch 200–1500 Hz in 10 Hz steps. |
| A / B / M | Select Iambic A or B / report the current mode. |
| L / R / H | Weight 10–90 % / dash length 1.3–6.0 dots / reset both to 50 % and 3.0. |
| D / C | Toggle raw display of unknown elements / clear displayed text. |
| S | Save settings. Wait for SAVE OK or check `flash=0` in the shell. |
| / | Show the settings overview. |
| ? | Query M, F, V, L, R, W, O, D or I without changing it. |

For example, key `..--..`, wait for QUERY and key `..` to check TX enable. In an adjustment screen, DIT and DAH change the value and the button exits. In Iambic B, releasing a squeeze during an element can produce an extra opposite element.

The OLED shows WPM, TX enable and WK, DT or RT. Its key indicator is empty at rest, half full while practising with TX OFF and full while keying with TX ON. It indicates keying logic, not measured RF. The decoder reads your own paddle.

### Shell reference

| Command | Effect |
|---|---|
| `cw status`, `cw status json` | Read status without waking the OLED. For scripts, select the JSON line only. |
| `cw cmd m`, `cw cmd w`, `cw cmd s` | Run the equivalent paddle command. The response is local. |
| `cw speed 25`, `cw mode b` | Set speed directly (5–60 WPM) or choose a paddle mode. |
| `cw stop`, `cw clear` | Stop output / clear the screen. In bridge mode stop also disables TX. |
| `cw oled off`, `cw oled on` | Disable display access / enable and probe again if needed. |
| `cw oled 60`, `cw oled 0` | Sleep after 60 seconds / disable automatic sleep. |
| `cw output buzzer`, `cw output sine`, `cw output both`, `cw output off` | Select audio outputs. This does not change TX enable. |
| `cw volume 80`, `cw sinevol 60` | Set separate output levels in percent. |
| `cw edge 5`, `cw sinetest` | Set sine envelope time (0–10 ms) / test the enabled sine path for three seconds. |
| `cw debug on`, `cw debug status`, `cw debug off` | Trace WinKey messages, check counters and stop tracing. |

**No display fitted?** The firmware probes 0x3C and, if needed, 0x3D. A failed probe shows ABSENT with the last I²C error. Keying continues without periodic retries. To skip probing at boot, use `cw oled off`, then `cw cmd s`. Use `cw oled on` and save again after fitting the display.

**Quiet receiver tests.** With the sine path enabled, GP10 can carry 125 kHz PWM even during silence. Use `cw sine off` to remove that path while retaining an active piezo. Use `cw cmd o` to toggle both outputs without losing the selection. With the master off, GP12 goes low and GP10 settles low after the envelope and DMA tail. Check for `GP10 carrier OFF`. WinKey configuration cannot override this local switch. Save with S if desired. An inactive audio path does not disable KEY.

### Connecting PC software

**WinKey mode** is the default. Select the keyer port in your application. The Pico accepts text and generates element timing. It implements a subset of the WinKey protocol and responds to Host Open with revision 23. Supported operations include echo test, status, character echo, speed, pause, clear and immediate keying. See [the parser](src/wk.h) for the exact command set.

**DTR/RTS mode** is for software that generates its own timing. Close other keyer clients. On the diagnostic port, enter:

```text
cw interface dtr
cw ptt rts
cw status
```

Open the keyer port with hardware flow control disabled and TX OFF. Some applications assert lines when opening a port. Release both lines, enable TX with I and allow at least 100 ms of idle time. Check `valid=1`, `armed=1` and `TX=1`. DTR controls GP15, RTS controls GP16. The PC sets lead and tail. USB scheduling and polling can affect edges.

Use `cw ptt off` for KEY only. Swap assignments with `cw interface rts` then `cw ptt dtr`. Interface selection clears the PTT assignment. Mapping changes disable TX. The bridge adds no intentional lead or tail. GP16 is not automatic PTT for paddle or WinKey operation. Use `cw stop` before closing the port and `cw interface winkey` to return.

**Linux pipes and Python** · The included [wkcw.py](tools/wkcw.py) client uses Python 3 and the Linux standard library. With TX OFF, WinKey mode selected and competing clients closed:

```bash
python3 tools/wkcw.py --dry-run "TEST DE DL2DBG"
python3 tools/wkcw.py -p /dev/ttyACM0 -w 18 "TEST"
date -u +"UTC %H %M" | python3 tools/wkcw.py -p /dev/ttyACM0
```

It reads a pipe to EOF. The revised client has been tested against a simulated serial peer. Hardware confirmation is pending. See the [German examples](tools/README.md).

<a name="build"></a>

## 2 · Wiring and building

[Open the schematic](docs/keyer_schaltplan.webp) · [Open the wiring drawing](docs/keyer_shematic.webp)

![Prototype schematic](docs/keyer_schaltplan.webp)

| GPIO | Physical pin | Connection |
|---|---:|---|
| GP4 / GP5 | 6 / 7 | I²C0 SDA / SCL for the OLED, 3.3 V logic |
| GP2 | 4 | Command button to GND, internal pull-up |
| GP10 | 14 | PWM sine output to an external low-pass filter |
| GP12 | 16 | Passive high-impedance piezo |
| GP13 / GP14 | 17 / 19 | DAH / DIT to GND, internal pull-ups |
| GND | e.g. 18 | Pico-side common |
| GP15 | 20 | KEY, active high, to isolated driver |
| GP16 | 21 | Optional PTT, active high, to separate isolated driver |
| GP24 | internal | VBUS detection on the original Pico |

Keep the radio side isolated. Check both outputs on the bench before connecting a transmitter. External pull-downs, e.g. 10 kΩ on suitable high-impedance inputs, help define the reset state. Firmware cannot control the pins before it starts.

### Build a UF2

Use a configured Zephyr workspace with west, the appropriate SDK and Raspberry Pi Pico HAL. The following example assumes a workspace at `~/zephyrproject`. Adjust the path to your installation.

```bash
cd ~/zephyrproject
source .venv/bin/activate
cd apps/pico-zephyr-winkeyer
west build -p always -b rpi_pico -d build .
```

Copy `build/zephyr/zephyr.uf2` to RPI-RP2 as described above. For incremental builds use `west build -d build`. The version string lives in [src/panel.h](src/panel.h). If the watchdog fails to link, verify both `CONFIG_WATCHDOG=y` and `CONFIG_WDT_RPI_PICO=y` in `build/zephyr/.config` and the enabled watchdog node in [app.overlay](app.overlay).

Keep the final 8 KiB of the 2 MiB flash free for two settings slots at offsets 0x1FE000–0x1FFFFF. The linker does not automatically reserve them. The firmware uses Zephyr's laboratory USB ID 2fe3:0004. Use the interface and serial number to distinguish devices.

### Inspect or clear the settings area

If `cw status` reports `flash=-17`, at least one sector contains unknown or damaged data. The keyer can still run, but normal saves are blocked. Only use this procedure on the original 2 MiB Pico with the documented flash layout.

1. Disconnect the radio, close WinKey clients and leave the paddle released. Use the diagnostic shell in idle WinKey mode with TX OFF.
2. Run `cw flash` for a read-only report. A and B can be EMPTY, VALID, FOREIGN or ERROR. Resolve read errors before proceeding.
3. Bare `cw factoryreset` prints a warning only. **Back up anything you need first.** The exact command `cw factoryreset confirm` irreversibly clears both settings sectors, including unrecognized data. Keep power connected.
4. Check for two EMPTY sectors with `cw flash`. Restart before saving to use defaults. Live settings stay in RAM until restart. Use `cw cmd s` afterwards to save again.

Each erased sector is read back and verified. If interrupted, one sector may already be blank. Inspect both before retrying.

<a name="bench"></a>

## 3 · Design and bench notes

### What happens when you interrupt a CQ?

During an early QLog test the paddle stopped a long message. On the next attempt the keyer played two characters and stopped. The second USB interface let us see a detail the audio could not reveal. The host still expected echoes for characters already discarded by the Pico.

A locally modified QLog based on v0.55.1 limited outstanding echoes to two and cleared the count on break-in. With that version we interrupted ABCDEFGHIJ and immediately sent 12345678 in full without reconnecting. This is a separate host-side change. Check your QLog version before assuming the same behaviour.

| Client | Observed during development |
|---|---|
| QLog | Detection, text and speed. Restart after break-in confirmed with the modified driver. |
| flwkey 1.2.4 | Text, speed and tune. Enable Pot for local speed reports. Min 10 and range 40 cover 10–50 WPM. The host can resend buffered text after break-in. |
| Fldigi | Text and speed worked. In the captured READ failed case Linux reported zero available bytes on a successful query. |

To reproduce a trace, run `cw debug on` on the second port and send a T from the PC application. In this example the PC enabled character echo.

```text
56613 RX 54 T TEXT [84]
56613 TX C4 . BUSY [196]
56974 TX 54 T CHAR ECHO [84]
```

Time is in milliseconds since boot. RX and TX are relative to the Pico. TX here is USB traffic, not RF. C6 signals busy with break-in and C0 means ready. Check `trace lost` for missing diagnostic records.

### Timing, threads and audio

At 18 WPM the standard dot is 1200/18 ms, or 666⅔ ticks at 10 kHz. [The timing engine](src/engine.h) carries fractional ticks forward and uses absolute deadlines. A late wake-up need not shift every later edge. Weighting adjusts the falling edge.

Zephyr schedules the CW main thread, the OLED thread and the trace thread alongside its shell. The CW thread checks contacts and USB between deadlines. The display writes changed pages over I²C. The trace thread formats records from a 256-entry queue. If the queue fills, diagnostics can be dropped without waiting for terminal output.

The piezo receives a square wave at the selected pitch. GP10 uses a 31,250 samples/s sine generator and 125 kHz PWM by default. DMA channels 10 and 11 and DMA IRQ 1 are reserved. Each block contains 32 audio samples, about 1.024 ms. DMA buffering affects the sidetone. GP15 follows the keying schedule. The sine envelope shapes local audio only.

### Failure handling and limits

- The CW thread feeds the hardware watchdog about every 100 ms. A stall should cause a reset after roughly two seconds. An active output may stay active until then.
- On detected USB loss the firmware drops KEY and PTT, disables TX and clears the WinKey session. A stalled application can leave USB connected.
- Bridge limits are 5 s continuous KEY and 60 s continuous PTT. Local tune is limited to 5 s. WinKey KEY IMMEDIATE has a separate 100 s limit.

### Measurements and open checks

The reference build was observed on the Pico side with a Siglent SDS1202X-E. These results describe development hardware, not a guarantee for every build.

| Test | Result |
|---|---|
| Startup | No unwanted positive trigger observed during the power-on test. |
| Timing | 18 WPM dot/dash 66.67/200 ms, 30 WPM dot 40 ms, 60 WPM dot/dash 20/60 ms. |
| Jitter | None visible on the scope. One late tick in the last 60 WPM O sequence was an internal 100 µs scheduling metric. |
| Audio | Envelope differences visible after filtering. Audible clicks disappeared after the DMA change. |
| Bridge | Dot–dash–dot with separate PTT observed. The Python test supplied 200 ms lead and tail. |
| Watchdog | Repeated resets during a deliberate ten-second main-thread stall. The stall was removed. |
| Still open | Data-only USB loss with continuous power, radio-side PC817 timing, full checks of the new OLED and audio switches. |

Run the C tests from the project root with `bash tools/test-host.sh`. With the radio disconnected, [bridge_scope.py](tools/bridge_scope.py) can exercise the two lines using pyserial. See the [German guide](README.de.md) for the procedure.

The paddle menu builds on ideas from [DL2DBG's ESP32 keyer](https://github.com/ukagit/iambic-keyer-esp32-touchpad). The [K3NG CW Keyer](https://github.com/k3ng/k3ng_cw_keyer) informed the break-in behaviour. The shell uses its own commands.

Reports from other stations are welcome. Include the client version, `cw status` and a short trace around the interruption. Remove private QSO text before posting.

**73 de DL2DBG**

## License

Original project code © 2026 DL2DBG, licensed under [Apache-2.0](LICENSE). Zephyr and third-party components retain their own licenses. See [NOTICE](NOTICE).
