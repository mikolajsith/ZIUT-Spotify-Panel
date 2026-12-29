# ZIUT Spotify Panel

A USB-powered ESP32-S3 desktop controller and 3.5-inch display for Spotify on Windows. The panel combines a physical rotary encoder, album artwork, ambient RGB lighting and a live PC hardware monitor in a custom 3D-printed enclosure.

![R1 enclosure render](assets/enclosure.png)

> **Project status:** working DIY prototype, with firmware and Windows bridge v3.2. The enclosure is digitally checked R1 CAD. The rendering above is a CAD visualization, not a photograph of the assembled device.

## What it does

- Shows the currently playing track, artist, album cover, playback progress and Spotify volume.
- Derives a dominant color from the album cover for the display background and 16-pixel RGB underglow.
- Controls the desktop Spotify application using one clickable rotary encoder.
- Switches to a hardware monitor for CPU/GPU temperatures, fan speeds, CPU load and RAM usage.
- Automatically reconnects to a configurable USB COM port and supports Windows login startup.
- Displays a pixel-art cat with animated cigarette smoke while waiting for Spotify.

| Waiting screen | Enclosure interior |
| --- | --- |
| ![Animated waiting screen](assets/waiting.gif) | ![Interior CAD view](assets/interior.png) |

![Music and PC monitor views](assets/music-and-monitor.png)

*Display previews are firmware simulations with illustrative track data and sample readings. CAD renders use illustrative screen content.*

## Quick start

### Hardware

- ESP32-S3-Zero (native USB-C)
- 3.5-inch 480 × 320 SPI ILI9488 TFT, 3.3 V logic
- EC11 rotary encoder module with push switch
- WS2812-compatible 4 × 4 RGB LED matrix (16 pixels)
- SN74AHCT125N 3.3 V-to-5 V data buffer and supporting passives
- Custom R1 enclosure, printed knob, hardware and wiring

See the [hardware guide](docs/HARDWARE.md), [English A3 wiring diagram](hardware/wiring/wiring-a3.pdf) and [enclosure assembly guide](docs/ASSEMBLY.md). Check your actual module pinout and physical dimensions before connecting or printing.

### Firmware

1. Install Arduino IDE with the **esp32** board package by Espressif Systems.
2. Install **GFX Library for Arduino** (Arduino_GFX) and **Adafruit NeoPixel** via Library Manager.
3. Open [firmware/Panel/Panel.ino](firmware/Panel/Panel.ino).
4. Select **ESP32S3 Dev Module**, enable **USB CDC On Boot**, and select the flash/PSRAM options that match your board.
5. Connect USB-C, select its serial port and upload. Close the serial monitor before launching the Windows bridge.

### Windows bridge

1. Start the desktop Spotify app and play a track.
2. Run `windows/Start.cmd` to test with a visible console.
3. Open the green notification-area icon and choose **USB port** if the selected COM port is incorrect (default COM3).
4. Once it works, exit the running bridge from the icon and run `windows/Install.cmd` once for login startup.

Uses built-in Windows PowerShell 5.1, .NET Framework, WinRT media sessions and Windows Core Audio. No Spotify developer account, API token, Python runtime or cloud service is required. The bridge controls the local Spotify audio session, independently of Windows master volume.

For temperature and RPM readings, install [LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor/releases), enable its remote web server on port 8085, and ensure the local URL `http://127.0.0.1:8085/data.json` works. Use loopback binding if available. If only `0.0.0.0` is available, keep inbound network access blocked. Older WMI-based monitors are also supported. See [Windows setup](docs/WINDOWS.md) for details.

## Controls

| Gesture | Action |
| --- | --- |
| Rotate clockwise | Spotify volume +2 percentage points |
| Rotate counterclockwise | Spotify volume −2 percentage points |
| Short press | Play / pause |
| Press and release after 0.7–5 seconds | Mute / unmute Spotify |
| Hold and rotate clockwise | Next track |
| Hold and rotate counterclockwise | Previous track |
| Hold for 5 seconds without rotating | Switch between music and PC-monitor views |

A press-and-turn issues one track change per press. Paused playback retains the artwork. When no Spotify session is available, the waiting animation appears.

## Enclosure

The R1 design measures 168 × 113.2 × 88.8 mm excluding the feet and knob, with a front face tilted 25° back from vertical. The bottom RGB diffuser illuminates the desk.

- [STL files](hardware/enclosure/stl/) — seven parts in print orientation
- [STEP files](hardware/enclosure/step/) — individual models and full assembly
- [A4 1:1 fit template](hardware/enclosure/fit-template.pdf) — print at 100% before ordering
- [Assembly guide](docs/ASSEMBLY.md) — materials, fasteners, assembly and measured clearances
- [CadQuery source](hardware/enclosure/source/) — parametric geometry and verification

![RGB underside CAD view](assets/underside.png)

## Repository structure

| Directory | Contents |
| --- | --- |
| `firmware/` | Arduino C++ sketch, embedded cat artwork, USB serial protocol |
| `windows/` | PowerShell bridge, C# audio and hardware-monitor integration, installer |
| `hardware/` | Circuit diagram, STL/STEP and CAD source |
| `docs/` | Setup, wiring, assembly, troubleshooting and protocol documentation |
| `assets/` | Rendered enclosure and simulated display previews |
| `tests/` | Native C++ firmware simulation with mock hardware |

## Development

The serial protocol is documented in [PROTOCOL.md](docs/PROTOCOL.md). Run the host-side simulation from the repository root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -I tests/firmware/mock -I firmware/Panel tests/firmware/test.cpp -o check
./check
```

The test exercises encoder direction, hold gestures, screen transitions, album-art acknowledgements, volume updates, waiting animation and timeouts. CI runs the same simulation. The Windows installer performs compilation and a JSON sensor-parser check locally before installation. Physical wiring, display behavior and dimensional fit still require checking on the actual hardware.

## Compatibility and limitations

- Windows 10/11 with the desktop Spotify app and a local playback session.
- A different audio device may take a moment to expose its Spotify session. The bridge selects active local sessions automatically.
- The display does not control Spotify Connect remote devices or browser-only Spotify volume.
- Actual temperature and fan availability depends on the PC hardware, monitor permissions and supported sensors. A missing reading is shown as `--`.
- Touch input is not implemented. The firmware uses the rotary encoder.
- No physical print tolerance or guaranteed universal fit is claimed for R1.

This is an independent DIY project, not affiliated with Spotify, Espressif, or LibreHardwareMonitor. No copyrighted album artwork is bundled. Actual cover images are retrieved from the user's running Windows media session for display.

## License

The project's original source code, CAD models, documentation and original
artwork are released under the [MIT License](LICENSE), to the extent that the
project contributors hold the rights to those materials. Third-party dependencies,
materials and trademarks remain subject to their own licenses and terms.
Spotify album artwork is not included or licensed by this project.
