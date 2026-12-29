# SlimCharge

**Keep your Lenovo Yoga Slim 7x plugged in and request an 80% charge limit on Windows 11 ARM64.**

[Download v0.1.0 preview](https://github.com/robrighter/SlimCharge/releases/tag/v0.1.0) | [Compatibility](#compatibility) | [Quick start](#quick-start) | [Build from source](#build-and-test)

SlimCharge is a small, portable Windows app for the Snapdragon X Elite Yoga Slim 7x. It uses the Qualcomm driver already on the laptop. There is no installer, background service, scheduled task, telemetry or separate driver.

> [!WARNING]
> Experimental hardware control, tested on one laptop configuration. **Full mode is unverified on this model.** The limit may survive a restart or remain in effect after a driver update prevents further changes. There is no verified factory reset. If you depend on charging to 100%, wait before applying Protect.

## Why SlimCharge exists

A laptop that spends most of its day on a desk can sit at 100% for hours. [Microsoft recommends](https://support.microsoft.com/en-us/windows/experience/power-battery/caring-for-your-battery-in-windows) keeping lithium-ion batteries in a moderate range, roughly 20-80% when practical, to help slow capacity loss. The tradeoff is less unplugged runtime when you leave your desk.

Many Lenovo owners use Conservation Mode for this. [Lenovo's Windows on ARM FAQ](https://support.lenovo.com/ie/en/solutions/HT516682) lists that feature as unsupported in Vantage on ARM. Windows Energy Saver reduces power consumption but does not set this charging ceiling.

SlimCharge asks the laptop's own battery manager to stop charging at a target percentage. You can close the app afterward. It cannot repair a worn battery, and this project has not measured long-term battery lifespan.

## Compatibility

Open **Start**, search for **System Information** (`msinfo32`), then compare System Model and BIOS Version/Date. SlimCharge checks the driver automatically when you open it.

| Component | Required for changes |
| --- | --- |
| Laptop | Lenovo Yoga Slim 7x 14Q8X9, model `83ED` |
| System | Windows 11 ARM64 on Snapdragon X Elite |
| BIOS | `NHCN62WW` |
| Qualcomm PMIC GLINK | `1.0.4458.2600`, exact driver file and path checked in [app.c](https://github.com/robrighter/SlimCharge/blob/main/app.c) |
| Power and permissions | Charger connected, readable battery percentage, administrator rights |

The app stays read-only if a compatibility check fails. Restart after pending driver updates. The check verifies the file on disk. Do not downgrade firmware or bypass checks to make a different configuration match.

## Quick start

1. Download **SlimCharge-0.1.0-arm64.zip** and its **.sha256** file from the [preview release](https://github.com/robrighter/SlimCharge/releases/tag/v0.1.0). GitHub's automatic source archives contain code only.
2. Compare the output of the following command in PowerShell with the checksum file, then extract the ZIP. The executable is unsigned. A matching checksum checks file integrity, not publisher identity. If unsure, review and build the source.

   ~~~powershell
   Get-FileHash .\SlimCharge-0.1.0-arm64.zip -Algorithm SHA256
   ~~~

3. Double-click **SlimCharge.exe** to see battery level, AC connection and charging activity. Normal launch is read-only. The display refreshes every three seconds.
4. To apply a limit, connect the charger, close the app and right-click **SlimCharge.exe**. Choose **Run as administrator**, select **Protect** and read the confirmation before accepting.
5. Watch for **Plugged in / Not charging** near 80%. A success message means the driver accepted the request. Windows does not report the configured thresholds back to SlimCharge.

## How the charging window works

| Mode | Resume around | Stop at | Intended use |
| --- | ---: | ---: | --- |
| Protect | 75% | 80% | Everyday desk use |
| Full | 95% | 100% | Experimental request for more runtime before travel |

**Why two numbers?** Suppose the battery reaches 80% and stops charging. If it dips to 78%, the five-point gap lets it stay idle. If you unplug and use it down to 73%, reconnecting should start a charge back toward 80%. At 78% on the way up, it should still be charging.

The lower number is a restart threshold while plugged in. You can use the laptop below 75% on battery. Applying Protect above 80% does not request a forced discharge.

## Troubleshooting

- **Buttons disabled?** Read the status above the buttons. Check AC power, administrator rights and the compatibility table.
- **Need a full charge?** With AC connected, run as administrator and choose Full. This requests a 95-100% window and may leave charging idle above 95%. Verify the result well before travel.
- **Still charging past 80%?** Check the actual percentage and charging state over several minutes. If it keeps climbing, record the values and report the issue. Avoid repeated writes.
- **Removing SlimCharge?** Delete the extracted files. Deleting the app does not undo a stored setting. If charging behaves unexpectedly, stop testing and contact Lenovo support.
\n## Evidence and limits

On one 83ED the PowerShell prototype reached 80%, showed AC connected without charging after a restart, and resumed charging after reconnecting at 73%. This does not establish the exact restart point or long-term persistence. Full mode has not been verified on this laptop. The GUI uses the same request, with no automatic changes on startup.

The implementation uses the installed Windows driver. It sends three 32-bit fields (enable, target percentage, five-point gap). No Qualcomm binaries are included. See the [Linux driver](https://codebrowser.dev/linux/linux/drivers/power/supply/qcom_battmgr.c.html) for protocol context and [a full-charge test on another device](https://lists.openwall.net/linux-kernel/2026/11/28/73).

## Build and test

Use a native ARM64 PowerShell 7 terminal with LLVM clang-cl and lld-link on PATH and the Windows SDK 10.0.26100.0 (including ARM64 libraries and resource compiler) in its standard location.

    .\build.ps1
    .\test.ps1
    .\package.ps1

The test checks both payloads, invalid selections, power gating, local compatibility, window controls and shutdown without submitting a request. Check.exe exit 10 indicates an unmatched hardware configuration. Release archives are in out/. Use git archive for a source snapshot.

## Contributions

Open an issue with model, BIOS, driver version, Windows build, requested mode and observed charging state. Remove serial numbers, usernames and device identifiers. Do not attach proprietary drivers. Keep hardware support conservative and include evidence for any compatibility change.

Independent community project. No affiliation with Lenovo or Qualcomm. MIT licensed.

