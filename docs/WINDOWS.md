# Windows setup and troubleshooting

The bridge runs in Windows PowerShell 5.1 with embedded C# compiled via Add-Type. It uses the Global System Media Transport Controls session manager to read media metadata and request transport actions, and Windows Core Audio to control the local Spotify audio session.

## Running and installing

Close any previously running EC11 bridge and Arduino serial monitor first. Start Spotify and play an audio track. Run `windows/Start.cmd` for the console version. The green tray icon appears near the Windows clock, possibly under hidden icons.

The expected connection message is `EC11/3 OK on COM3` (or the selected port). Right-click the tray icon, select **USB port**, then select or enter the correct COM name. The choice is saved.

To enable automatic start at Windows login, exit the console bridge via **Exit panel**, then run `windows/Install.cmd` from the extracted repository. The installer checks the Windows dependencies and compiles the C# source, verifies the hardware-monitor parser and copies the runtime files into `%LOCALAPPDATA%\ZIUT\PanelEC11\v3`. It creates a per-user startup shortcut. The bridge runs in the background without a main window.

`windows/Disable-autostart.cmd` removes the shortcut. Use **Exit panel** to stop an existing process. Run the installer again after updating the Windows source. The chosen COM port and existing startup location are preserved. For an update from the original Polish v3.1/v3.2, the English firmware changes display text; re-uploading it is optional because protocol EC11/3 is unchanged.

## LibreHardwareMonitor

CPU load and RAM are supplied by Windows. Temperatures and RPM are optional. Modern LibreHardwareMonitor versions provide JSON over HTTP; the older WMI provider was removed in 0.9.5 (see [upstream issue #2143](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor/issues/2143)).

1. Download LHM from its [official releases](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor/releases).
2. Start it, enable the relevant hardware sensors, and confirm the temperatures and fans appear in its own window. Some hardware sensors may require elevated privileges.
3. In **Options → Remote Web Server**, select port **8085** and **127.0.0.1** if offered. If the only suitable option is **0.0.0.0**, keep Windows Firewall blocking inbound access from other hosts. Do not add a network-facing allow rule. The bridge expects local access without HTTP authentication.
4. Enable **Run** / **Active** and type the URL exactly into a browser or run this in PowerShell:
   ```powershell
   Invoke-RestMethod 'http://127.0.0.1:8085/data.json'
   ```
   Do not add tracking query parameters to the URL.
5. Keep LHM running; use its own startup/minimize options if desired.
6. On the panel, hold the encoder for five seconds to switch to PC monitor.

The bridge prefers CPU Package or Tctl and GPU Core temperatures. A CPU-named fan is preferred; otherwise a generic system fan may be shown. It does not fabricate missing sensors. Zero RPM is a valid reading. Older LHM and OpenHardwareMonitor WMI sources are fallbacks if HTTP has no readings.

## Diagnostics

Run `windows/Diagnostics.cmd` to check Windows without opening COM or altering audio volume. An example sensor packet is `M57|63|1080|1320|24|51|1`. Here the values are CPU °C, GPU °C, CPU/system fan RPM, GPU fan RPM, CPU load %, RAM usage %, and a CPU-fan flag. `-1` means missing.

| Symptom | Check |
| --- | --- |
| No large app window | Normal in installed mode. Look for the green tray icon. Run Start.cmd if not already running. |
| Panel already running | Exit it from the tray before starting a second instance. |
| No COM port | Check Device Manager and USB data cable. Select the correct port in the tray. |
| Port busy | Close Arduino serial monitor, previous bridges and other serial applications. |
| Waiting screen stays on | Play local Spotify audio and check the firmware handshake / console logs. |
| Artwork missing | Windows must supply the media session thumbnail. Check bridge logs. |
| Volume controls unavailable | Check that Spotify is producing a local audio session in the Windows mixer. |
| Temperature or RPM show -- | Verify LHM readings, server port, exact JSON URL and diagnostic output. |
| Device disconnects | Investigate cable, power rails and wiring; isolate RGB during troubleshooting. |

Logs are located in `%LOCALAPPDATA%\ZIUT\PanelEC11`, in `panel.log` and `start-error.log`. The process is typically `powershell.exe`. No Spotify credentials or API tokens are needed. Do not commit machine-specific settings or logs.
