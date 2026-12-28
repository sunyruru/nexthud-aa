# NEXTHUD-AA: install guide

NEXTHUD-AA draws the route guidance of Android Auto (turn arrow, distance, road name) on the factory HUD of a BMW G30. It is an **add-on to [nbt-aad](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)**, the program that brings Android Auto to iDrive 6: you need both. If the car has no nbt-aad yet, this installer puts it in as well. The HUD pictures are from NEXTHUD by 충남||불나방 (G30-ID6).

**Free of charge, never for sale.** You may use, change and share it for non-commercial purposes (PolyForm Noncommercial 1.0.0, file `LICENSE`). Selling it, or installing it for money under any name, is not allowed. Keep `LICENSE` and `NOTICE` when you pass it on.

The iDrive menu follows the language of the car (English for all languages but Korean, a few words in Chinese). **The texts drawn on the HUD itself are Korean for now**, and so are the speed-camera data (Korea only) and the feature guide.

Everything here is done with the **car parked**.

## Does it fit my car?

All of these must be true:

- BMW 5 series **G30** (built from about 2017 to June 2019) with the factory HUD and the digital instrument cluster
- **iDrive 6** (NBT EVO). A home screen made of tiles is iDrive 7: that does not work
- iDrive has a **CarPlay menu**. No iPhone is needed: nbt-aad uses the Wi-Fi made for CarPlay
- an Android phone with wireless Android Auto

G31, G32, G11/G12, G01/G02 with iDrive 6 and the factory HUD may work; nobody has confirmed it. F-series cars and iDrive 7 do not work.

NEXTHUD for CarPlay can stay installed beside it from 0.7 on (tested on a PC, not yet in a car). The phone that is connected has the HUD; do not connect two phones at once. Tick "CarPlay compatibility" in nbt-aad's Settings when you use both.

## 1. What you need

| | |
|---|---|
| Laptop | Windows 10 or 11 (macOS and Linux: `tools/install.sh`, not tried on a real Mac) |
| OBD-ENET cable | from the OBD socket of the car to the network port of the laptop (or a USB network adapter). Wi-Fi and Bluetooth OBD adapters do not work |
| Internet on the laptop | in the car too, from a phone hotspot or USB tethering: enabling SSH needs it |
| Bavarian SSH Client | enables SSH on the head unit: https://ssh.bavarian-aa.uk/ |
| This package | the zip `nexthud-aa-install-<version>-en.zip` |

**Coding.** iDrive must be allowed to show added menus. Many cars are already coded, so **install first**; after the restart `[2] Status` says "Coding is there" or "Coding needed". If needed, set one of these to `aktiv` in the head unit, 3000 HMI: `REMOTE_HMI`, `A4A`, `A4A_REMOTE_APPS`, `TOUCH_COMMAND` (BimmerCode in expert mode, E-Sys, or a coding service). This installer does no coding.

## 2. Settings of an nbt-aad that is already there

Skip this if nbt-aad is installed together with NEXTHUD-AA. In iDrive: Android Auto > **Settings > Cluster & HUD**

| Setting | Value |
|---|---|
| Show navigation in HUD/gauge cluster | **checked** (also when you switch NEXTHUD off) |
| Cluster map profile | **Off** |

**Sound settings.** Leave them alone if you never changed them: the two below are off at first. In one car the head unit restarted by itself twice at the moment a spoken direction was sent to the car's navigation sound. The cause is not known yet. If this happens to you, try this in Android Auto > **Settings > Audio** (not confirmed to help):

- "Prompts on car radio (BT, beta)" is on: switch it **off**.
- "Use Native Audio instead of Bluetooth" is on: switch "Nav prompts mixed into Music" **on**. It only helps while Android Auto plays music.

Do not remove an older nbt-aad. If it came from NbtApps, update it in that app on the phone.

## 3. At home

1. Make a folder `C:\bmw` and extract the zip into it.
2. Put the Bavarian SSH Client into `C:\bmw` too.
3. Double-click **`01_Prepare.cmd`**. If Windows warns, choose More info > Run anyway. It asks whether the car already has Android Auto: `y` if so; with `Enter` it downloads nbt-aad from its official releases (about 2 MB). It also puts shortcuts on the desktop. It changes no Windows setting.
4. Try once to give the laptop internet from your phone (hotspot or USB tethering).

## 4. In the car: connect

1. Park, start the engine, plug in the ENET cable, wait about a minute. "No internet" on that connection is normal.
2. Give the laptop internet from the phone.
3. Open **BMW 1 Enable SSH** on the desktop and press **Enable SSH**.
4. Open **BMW 2 Install NEXTHUD-AA**. Address and password are automatic. "This car now" shows what is there.

## 5. Install

1. Press **`1`**, read what changes, press **`y`**. If anything fails, everything is put back at once. The original files are kept on the head unit and in the folder `backups` on the laptop: do not delete it.
2. Answer `y` to restart the head unit. If that does not work, hold the volume button for about 30 seconds.
3. Switch the phone hotspot off. If Android Auto is new in this car, pair the phone anew over Bluetooth (delete old pairings on both sides), set **Audio** on and **Apps** off for it in iDrive, then open Media/Radio > Android Auto.
4. Start a route in Android Auto, still parked.
5. Enable SSH again (the restart switched it off) and press **`2`** Status. Every line marked `[!]` says what to do.

After the first install the HUD pictures are off, so HUD and cluster still show Android Auto's usual arrows.

## 6. Switch the HUD on

If the summary shows only `[OK]`, press **`3`** HUD on. From then on the laptop is not needed. In iDrive, **Android Auto HUD Settings** has the on/off switch, themes, number fonts and gauges.

## 7. Update

> **0.6.4 and older cannot be updated to 0.7 from a USB stick. Install 0.7 once with the laptop:** the new `02_Install.cmd`, `1`, restart. Do not uninstall first: the old version is cleaned up, your settings are moved, and nbt-aad stays. From 0.7 on, USB works again.

- **From a USB stick, without the laptop** (0.7 or newer in the car; FAT32 or exFAT): extract the new zip on the PC, open its folder `COPY TO USB` and copy the folder `nexthud-aa` in it to the top of the stick. In the car, parked: iDrive > Android Auto HUD Settings > Update and tools > Update from USB > Install from USB and restart. Do not switch the car off or pull the stick out until the screen has been off and on again.
- **With the laptop:** extract the new zip beside the old folder, run its `02_Install.cmd`, press `1`, restart.

Settings are kept either way. "Go back to the previous version" is on the same iDrive page (not from 0.7 to 0.6.4 or older).

## 8. Back to how it was

| You want | Do this |
|---|---|
| Android Auto's own HUD arrows | iDrive > Android Auto HUD Settings > NEXTHUD > uncheck "NEXTHUD on", or `[4]`. No restart |
| NEXTHUD-AA removed | `[5] Uninstall`, `y`, restart. Android Auto and NEXTHUD for CarPlay stay |

## 9. When something is wrong

`Troubleshooting.txt` at the top of the package lists what to do for each message; it needs no internet. `[6] Save diagnostics` makes one file on the desktop to send to whoever helps you. If the screen stays dark after a restart: enable SSH and run `03_Repair.cmd`.

## What changes in the car

| Path on the head unit | Change |
|---|---|
| `/var/opt/hmi/data/rw/Plugins/NexthudAA` | the plugin folder |
| `/var/opt/hmi/data/rw/Plugins/CarPlayMenu` | only if 0.6.4 or older was installed: moved to the backups; a NEXTHUD for CarPlay that it had replaced is put back |
| `/bin/start_screen.sh` | one line |
| `nbt-aad.env` | two lines |
| `/opt/aa`, `/opt/hmi/ID5/data/ro/Plugins/NbtAad` | only if the car had no nbt-aad: its official files |
