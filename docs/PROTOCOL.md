# EC11/3 serial protocol

USB CDC, 115200 baud. Messages are ASCII lines ending in LF, optionally CRLF. Commands remain unchanged in the English release.

## From Windows to ESP32

| Message | Meaning |
| --- | --- |
| `?EC11` | Handshake; device responds EC11/3 and its active view |
| `I` | No active Spotify session (idle) |
| `TrrggbbTitle\|Artist` | Six-digit uppercase RGB hex color followed by ASCII title, separator and artist |
| `Ayy<pixels>` | 64-pixel album-art row, 2-digit uppercase hex row index yy (00–3F), 256 uppercase RGB565 hex digits |
| `Sppppprrggbb` | Playback flag (0/1), four decimal digits of progress 0000–1000, six uppercase RGB hex digits |
| `V64\|0` | Volume percentage (0–100 or -1) and mute flag (0/1) |
| `M57\|63\|1080\|1320\|24\|51\|1` | CPU/GPU temperatures, CPU/system and GPU fan RPM, CPU/RAM %, CPU-fan flag |

The bridge converts artwork to 64 × 64 RGB565 and sends rows in order. Firmware scales rows 3× to 192 × 192 using a small shared pixel buffer. After a successful title packet the device returns TITLE. It acknowledges every eighth row with BLOCK, and row 63 with ART. The host waits for acknowledgements. Invalid or out-of-order rows are ignored.

## From ESP32 to Windows

| Message | Meaning |
| --- | --- |
| `BOOT` | Firmware boot or stale music data refresh request |
| `EC11/3` | Protocol version |
| `TITLE`, `BLOCK`, `ART` | Acknowledgements |
| `VOL +`, `VOL -` | Change Spotify's local session volume by 2 percentage points |
| `MUTE` | Toggle mute |
| `PLAY_PAUSE` | Toggle playback |
| `NEXT`, `PREV` | Next or previous track |
| `VIEW PC`, `VIEW MUSIC` | Current screen; enable sensor polling or request music refresh |

Volume and sensor values use -1 for missing data. Pause preserves artwork. While waiting, the animation reuses the album row buffer and only redraws the relevant strips. A stale music session returns to idle after 10 seconds. Stale sensor readings are cleared after roughly 6.5 seconds.

The firmware is single-threaded; the Windows hardware sensor worker runs in a separate background thread.
