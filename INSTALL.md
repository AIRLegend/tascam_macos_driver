# Installing the US-1800 driver

For using a TASCAM US-1800 with a Mac. You do not need Xcode, a compiler or any other tools.

**You need:** a Mac with macOS 12 or later, its administrator password, the US-1800 with its power supply, and a USB cable that
fits the Mac. A MacBook Air has only USB-C ports, so use a USB-C to USB-B cable, or the original cable with a simple adapter.
Avoid USB hubs.

## 1. Install

1. Download `US1800-driver-<version>.pkg` from the [Releases page](https://github.com/AIRLegend/tascam_macos_driver/releases) (under **Assets**).
2. Close music and recording apps, then double-click the downloaded file.
3. macOS will probably say it **could not verify** the file. That is expected: the driver is not registered with Apple.
   Click **Done** (not "Move to Trash").
4. Open **System Settings > Privacy & Security**, scroll down to the message about `US1800-driver`, click **Open Anyway** and
   confirm. If the message is missing, double-click the file again and go straight back to that page.
5. Follow the installer and enter the Mac's password when asked. Sound cuts out for a moment near the end.

Only do this with a copy you got from someone you trust.

## 2. Connect

1. Plug the US-1800 directly into the Mac and turn it on.
2. If the Mac asks whether to **allow the accessory to connect**, click **Allow**.
3. Wait about 10 seconds.

## 3. Choose it as the sound device

1. Open **System Settings > Sound**.
2. Under **Output**, select **TASCAM US-1800**. Do the same under **Input** to record.
3. On the front of the US-1800, turn **MONITOR MIX** to **COMPUTER** to hear the Mac, and turn up the volume slowly.

In GarageBand, choose it under **Settings > Audio/MIDI**; in Logic, under **Settings > Audio > Devices**. If the Mac asks to let
the app use the **microphone**, click **Allow**: recording is silent without it.

Mic gain, pad and +48 V phantom power are controls on the unit itself. Set the project to **48 kHz**, the only rate supported.

The driver starts by itself at each login, and the unit can be unplugged and plugged back in at any time.

## If something does not work

| Problem | Try |
|---|---|
| **TASCAM US-1800** is not in the Sound list | Restart the Mac |
| It is listed, but there is no sound | Check the power, the cable and that MONITOR MIX is at COMPUTER. Unplug the unit, wait 5 seconds, plug it in again |
| Recording is silent | **System Settings > Privacy & Security > Microphone**: turn on the recording app, then reopen it |
| It stopped working after a restart | **System Settings > General > Login Items & Extensions**: make sure `us1800d` is allowed in the background |

Still stuck? Open **Terminal**, paste this line, press Return, and send the result to whoever is helping you:

```sh
sh "/Library/Application Support/US1800/check.sh"
```

## Update or remove

To update, install the newer `.pkg` the same way. To remove the driver, paste this into Terminal and enter the password (nothing
appears while you type it):

```sh
sh "/Library/Application Support/US1800/uninstall.sh"
```

The driver is installed for the user who is logged in. Another user of the same Mac should log in and run the installer too, and
only one user should be logged in while using the unit.
