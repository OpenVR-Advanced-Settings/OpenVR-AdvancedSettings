![language](https://img.shields.io/badge/Language-C%2B%2B17%2C%20QML-green.svg) 
![dependencies](https://img.shields.io/badge/Dependencies-OpenVR%2C%20Qt5%2C%20Python3-green.svg)
![license_gpl3](https://img.shields.io/badge/License-GPL%203.0-green.svg) 

[![Discord Shield](https://discordapp.com/api/guilds/593808397304987648/widget.png?style=shield)](https://discordapp.com/invite/cW6cRyv)

# OpenVR Advanced Settings Overlay
Adds an overlay to the OpenVR dashboard that allows access to advanced settings and useful utilities.

![Example Screenshot](docs/screenshots/InVRScreenshot.png)

* [Features](#features)
* [Usage](#usage)
  * [Windows](#windows)
     * [Steam](#steam)
     * [Standalone](#standalone)
  * [Linux](#linux)
     * [Steam for Linux](#SteamLinux)
     * [Standalone](#standalone-linux)
     * [Building from Source](#building-from-source)
  * [Guides](#guides)
  * [Bindings](#bindings)
     * [Music](#music)
     * [Motion](#motion)
     * [Misc.](#misc)
	 * [System.](#system)
     * [Haptics.](#haptics)
  * [Default Bindings](#default-bindings)
     * [Vive Wands](#vive-wands)
     * [Valve Index Controllers (Knuckles)](#valve-index-controllers-knuckles)
     * [Steam Frame Controllers](#steam-frame-controllers)
     * [WMR](#wmr)
     * [HP Reverb G2 Controllers](#hp-reverb-g2-controllers)
     * [Touch](#touch)
     * [Headset](#headset)
     * [Other Controllers](#other-controllers)
  * [Command Line Arguments](#command-line-arguments)
  * [INI File Options](#ini-file-options)
  * [Preview builds](#preview-builds)
  * [Un-Installing](#un-installing)
* [Documentation](#documentation)
  * [Top Page](#top-page)
  * [- Motion Page](#--motion-page)
  * [- Orient Page](#--orient-page)
  * [- Rotation Page](#--rotation-page)
  * [- SteamVR Page](#--steamvr-page)
  * [- SteamVR Pair Page](#--steamvr-pair-page)
  * [- Audio Page](#--audio-page)
  * [- Video Page](#--video-page)
  * [- Chaperone Page](#--chaperone-page)
  * [- Utilities Page](#--utilities-page)
  * [- Statistics Page](#--statistics-page)
  * [- Settings Page](#--settings-page)
* [How to Compile](#how-to-compile)
  * [Building on Windows](#building-on-windows)
  * [Building on Linux](#building-on-linux)
* [Translations](#translations)
* [Notes:](#notes)
* [Common Issues:](#common-issues)
* [License](#license)

# Features

Do all this without leaving VR:

- Set supersampling values.
- Enable/disable motion smoothing and advanced supersample filtering.
- Save supersampling and reprojection settings into profiles.
- Change several chaperone settings not accessible via SteamVR settings (to e.g. make it completely invisible).
- Chaperone Proximity Warning: Several warning methods can be configured.
- Chaperone Profiles: Allows to quickly switch chaperone geometry and settings while in VR.
- Temporarily move and rotate the playspace.
- Floor height fix, for knuckles and wands.
- Floor Center fix.
- Display several performance statistics and other statistics (e.g. headset rotations).
- Control audio devices, volumes and mirror devices.
- Control microphone as push-to-talk or push-to-mute via VR controller button.
- Simple Alarm Clock
- Player height adjust toggle
- Snap Turn option.
- Advanced Space Features: gravity, space-turn, and space-drag
- Control media players (Pause/Play, Next Song, Previous Song, Stop).
- Send keyboard inputs (like Alt+Tab, Alt+Enter, Backspace, etc.).
- Bind VR controller buttons to send keyboard inputs (for example to mute VOIP applications while in VR).
- Center Marker with rotation indicator.
- All the above also available from a window on the desktop.

# Usage

## Windows

### Steam

Get it on Steam at [OVR Advanced Settings](https://store.steampowered.com/app/1009850/OVR_Advanced_Settings/)

**Note:** Please Un-install Other Versions Before Installing Via Steam.

### Standalone

Download the newest standalone archive from the [release section](https://github.com/OpenVR-Advanced-Settings/OpenVR-AdvancedSettings/releases) and unpack the archive.

To install for the first time simply start AdvancedSettings.exe once while SteamVR is running. It will register with SteamVR and automatically starts whenever SteamVR starts (Can be disabled in the settings).

To upgrade an existing installation first stop SteamVR and delete the old application folder (or override it). Then start SteamVR and run AdvancedSettings.exe once.

## Linux

### Steam for Linux

Get it on Steam at [OVR Advanced Settings](https://store.steampowered.com/app/1009850/OVR_Advanced_Settings/)

**Note:** Please Un-install Other Versions Before Installing Via Steam.

### Standalone Linux

Download the newest standalone archive from the [release section](https://github.com/OpenVR-Advanced-Settings/OpenVR-AdvancedSettings/releases) and unpack the archive.

In the standalone version of linux some Libraries may be required and not included in the build, these should in most cases be included with most linux distributions.

 - Pipewire (or potentially pulse if compiled with that option)
 - X11
 - C/C++ runtime libraries
 - Vulkan and OpenGL libraries (graphics drivers should provide)
 - SteamVR

Simply Run `AdvancedSettings`, and it should handle the initial install

### Building from Source

Detailed instructions are available [here](docs/building_for_linux.md).

## Guides

### Overall Feature Overview Guides

- [Kung's 3.0 New Feature Guide (video/youtube)]( https://youtu.be/2ZHdjOfnqOU )

### SteamVR Input System (keybinds for app)

- [Steam VR Input System (text)](docs/SteamVRInputGuide.md)

### Keyboard Binding System

- [Keyboard Input Guide (text)](docs/keyboard_input_guide.md)

### Pairing Cheat Sheet

- [Pairing Cheat Sheet (text)](docs/pairing_guide.md)

## Bindings

For information on how to properly set-up bindings see: [SteamVR Input System Guide](#guides)

The following actions currently exist:
### Music

Actions associated with media player.

|    Action     |     Type      |  Explanation  |
| ------------- | ------------- |  ------------ |
| Play Next Track | Binary/Button | The same as using the media keys. Tells a media player to play the next song.|
| Play Previous Track | Binary/Button | The same as using the media keys. Tells a media player to play the previous song. |
| Pause/Play Track | Binary/Button | The same as using the media keys. Tells the media player to press play/pause. |
| Stop Track| Binary/Button | The same as using the media keys. Tells the media player to stop playback. |

### Motion

Actions associated with motion tab, and motion.

Override actions will take priority over non-override actions during simultaneous activation. Example: binding space turn to single click and space drag (override) to double click on the same physical button.

|    Action     |     Type      |  Explanation  |
| ------------- | ------------- |  ------------ |
| Left Hand Space Turn | Binary/Button | Rotates PlaySpace based on left controller rotation while held. |
| Right Hand Space Turn | Binary/Button | Rotates PlaySpace based on right controller rotation while held. |
| Left Hand Space Drag | Binary/Button | Moves PlaySpace based on left controller position while held. |
| Right Hand Space Drag | Binary/Button | Moves PlaySpace based on right controller position while held. |
| Right Hand Space Orient | Binary/Button | Orients PlaySpace based on right controller orientation while held. |
| Left Hand Space Orient | Binary/Button | Orients PlaySpace based on left controller orientation while held. |
| Left Hand Space Turn (Legacy) | Binary/Button |Deprecated, functions identically as non legacy versions. |
| Right Hand Space Turn (Legacy) | Binary/Button |Deprecated, functions identically as non legacy versions. |
| Left Hand Space Drag (Legacy) | Binary/Button |Deprecated, functions identically as non legacy versions. |
| Right Hand Space Drag (Legacy) | Binary/Button |Deprecated, functions identically as non legacy versions. |
| Swap Active Space Drag to Left Hand (Override) | Binary/Button | Deprecated |
| Swap Active Space Drag to Right Hand (Override) | Binary/Button | Deprecated |
| Gravity Toggle | Binary/Button |  Toggles Gravity state when pressed. |
| Gravity Reverse | Binary/Button |  Temporarily Reverses Gravity while held. |
| Reset Offsets | Binary/Button |  Resets your offset and rotation to 0. |
| Apply Offsets | Binary/Button | Recalibrates center/rotation from offsets |
| Height Toggle | Binary/Button |  Shifts the gravity floor level by offset configured in motion tab. If gravity is inactive: also shifts the user's current y-axis position by offset configured in motion tab. |
| Snap-Turn Left | Binary/Button |  Rotates a set value to the left based on settings in motion tab. |
| Snap-Turn Right | Binary/Button |  Rotates a set value to the right based on settings in motion tab. |
| Smooth-Turn Right | Binary/Button | Rotates an amount per frame to the right based on settings in motion tab. |
| Smooth-Turn Left | Binary/Button | Rotates an amount per frame to the left based on settings in motion tab. |
| Auto-Turn Toggle | Binary/Button | Toggles the Auto-Turn Feature on/off.

### Misc.

Actions that don't have a clear category.

|    Action     |     Type      |  Explanation  |
| ------------- | ------------- |  ------------ |
| X-Axis Lock Toggle | Binary/Button | Toggles the lock of the X-Axis for offsets.|
| Y-Axis Lock Toggle | Binary/Button | Toggles the lock of the Y-Axis for offsets.|
| Z-Axis Lock Toggle | Binary/Button | Toggles the lock of the Z-Axis for offsets.|
| Chaperone Toggle | Binary/Button | Toggles the chaperone on/off. |
| Keyboard Shortcut One | Binary/Button | Sends the key sequence defined the the settings file. Defaults to Ctrl+Shift+M (Discord default toggle mute). |
| Keyboard Shortcut Two | Binary/Button | Sends the key sequence defined the the settings file. This has no default sequence. |
| Keyboard Shortcut Three | Binary/Button | Sends the key sequence defined the the settings file. This has no default sequence. |
| Key Press Misc | Binary/Button | Sends the key press defined in the settings file. Defaults to F9 |


### System.

Actions That will stay active regardless of the situation.


|    Action     |     Type      |  Explanation  |
| ------------- | ------------- |  ------------ |
| Push to Talk | Binary/Button |  Acts as starter for PTT, can mute if push-to-mute is selected.|
| Add Left Haptic Click | Binary/Button | simulates a "click" with controller haptics. (left hand)
| Add Right Haptic Click | Binary/Button | simulates a "click" with controller haptics. (right hand)
| Key Press System | Binary/Button | Sends the key press defined in the settings file. Defaults to F9 |
| Exclusive Input Toggle | Binary/Button | Switches between App and OVRAS keybinds, *note:* OVRAS's system Key-Binds remain active all the time

### Haptics.

These Actions are Hidden, They are bound by default. They allow the application to use the haptics and proximity sensor in HMD's.

|    Action     |     Type      |  Explanation  |
| ------------- | ------------- |  ------------ |
| Haptics Left | Vibration | Handle for haptic events on the Left Controller. **Do not "bind" this action**|
| Haptics Right | Vibration | Handle for haptic events on the Right Controller. **Do not "bind" this action**|
| Proximity Sensor | Binary/Button | Connects Automatically to your HMD's proximity sensor. **Do not "bind" this action**, it will cause un-predictable behavior. |


## Default Bindings

### Vive Wands

- Menu Button (both hands)
  - **Single Click**: Space Turn (respective hand)
  - **Double Click**: Space Drag (respective hand)
- TrackPad (right hand)
  - **D-pad Down click**: Push-to-Talk
- Haptics bound

### Valve Index Controllers (Knuckles)

- B Button (both hands)
  - **Single Click**: Space Turn (respective hand)
  - **Double Click**: Space Drag (respective hand)
- Trigger (left hand)
  - **Click**: Push-to-Talk
- Haptics bound

### Steam Frame Controllers

- D-pad Up (left hand) and Y Button (right hand)
  - **Single Click**: Space Turn (respective hand)
  - **Double Click**: Space Drag (respective hand)
- D-pad Down (left hand) while touching X and A (right hand)
  - **Chord**: Reset Offsets
- Bumper (left hand)
  - **Click**: Push-to-Talk
- Haptics bound

### WMR

- Menu Button (both hands)
  - **Single Click**: Space Turn (respective hand)
  - **Double Click**: Space Drag (respective hand)
- TrackPad (right hand)
  - **D-pad Down click**: Push-to-Talk
- Haptics bound

### HP Reverb G2 Controllers

- Y Button (left hand) and B Button (right hand)
  - **Single Click**: Space Turn (respective hand)
  - **Double Click**: Space Drag (respective hand)
- Trigger (left hand)
  - **Click**: Push-to-Talk
- Haptics bound

### Quest Controllers (Touch)

- Y Button (left hand) and B Button (right hand)
  - **Single Click**: Space Turn (respective hand)
  - **Double Click**: Space Drag (respective hand)
- Trigger (left hand)
  - **Click**: Push-to-Talk
- Haptics bound

### Headset

- Proximity sensor bound to the Proximity Sensor action, used by the Audio page's proximity mute option. This applies to any headset.

### Other Controllers

There are no default bindings for other controllers, so you will need to make your own.


## Command Line Arguments

The application (`AdvancedSettings.exe`) can be run with the following optional arguments:

`"--desktop-mode"`: Creates a settings window on the desktop, but not in VR.

`"--force-no-sound"`: Forces sound effects off.

`"--force-no-manifest"`: Forces not using a `.vrmanifest`.

`"--force-install-manifest"`: Force installs the `.vrmanifest` and adds the application to autostart. If you're having issues with autostart not working try running the program once with this set. The program will exit early when this flag is set.

`"--force-remove-manifest"`: Force uninstalls the `.vrmanifest`. This should be done every time the application is uninstalled. On Windows it is automatically done by the uninstaller. The program will exit early when this flag is set.

`"--reset-steamvr-settings"`: Resets the SteamVR settings we adjust to Steam's Default Values.

## INI File Options

There are some features that can only be enabled by directly specifying them in the .ini file. On windows the .ini file can be found at `Users\username\AppData\Roaming\AdvancedSettings-Team\OpenVRAdvancedSettings.ini`.

When adding options to the .ini file, they must be added under the correct section to function.

Currently the following ini-file-only settings exist:

Under `[playspaceSettings]` adding `showLogMatricesButton=true` will enable a button in the Offsets Tab that when pressed will write a section to the log file containing the current pose matrix data for tracked devices and universe settings.

Also under `[playspaceSettings]` adding `simpleRecenter=true` will disable a workaround that allows seated recenter to function on non-lighthouse devices. The workaround instantly applies a second seated recenter whenever a seated recenter is executed. Because simpleRecenter=true will break non-lighthouse seated mode, and true/false behavior is indistinguishable on lighthouse devices, usage of simpleRecenter=true is not recommended.

Under `[playspaceSettings]` `frameDashboardFix` controls, on frame Streaming client, the offsets are reset when you pull up the dashboard, defaults to true.

Under `[playspaceSettings]` `frameFloorPanelForced` controls, on frame Streaming client, Forces you to set floor height on launch, defaults to true. Disabling or skipping this will cause motion to have issues.

Under `[utilitiesSettings]` adding `vrcDebug=true` will enable some buttons in the Utilities Tab to toggle debug panels in VRChat.

Under `[applicationSettings]` adding `enableDebug=true` will show a "Debug State" text box in the Settings Tab. Changing the debug state number may be used for in-dev branch builds. At this time, it doesn't do anything on the master build.

## Un-Installing

### Windows

- Automatically
  - Run the un-installer, It should be wherever you isntalled OVRAS
- Semi-Manually
  - Run AdvancedSettings.exe with the command --force-remove-manifest
  - delete install directory
  - (optional) delete logs and settings `%appdata%/AdvancedSettings-Team` (`C:\Users\<username>\AppData\Roaming\AdvancedSettings-Team`)
- Manually
	- go to steam install/config directory (C:\Program Files (x86)\Steam\config by default)
    - edit the appconfig.json to remove the path pointed to Advanced Settings (`C:\\Program Files\\OpenVR-AdvancedSettings\\manifest.vrmanifest` by default)
    - delete install folder, settings and log files manually

# Documentation

## Top Page

<img src="docs/screenshots/RootPage.png" width="800" alt="Root Page">

- **Profiles**
  - **Video Profile**: Allows to apply Video profiles. Profiles can be created on the Video page
  - **Chaperone Profile**: Allows to apply chaperone profiles. Profiles can be created on the Chaperone page
- **Stats** Displays some basic statistics for your current session.
- **Microphone**: Allows to set the microphone volume and to mute/unmute it.
- **Push-to-Talk**: Enable/disable push-to-talk.

## - Motion Page

<img src="docs/screenshots/MotionPage.png" width="800" alt="Motion Page">

- **Space Drag**: Allows shifting your playspace by dragging your controller, Binds must be set via SteamVR Input system.
  - **Left/Right Hand/Custom**: Toggles functionality for selected bind/device(must be active in addition to binding via input system to work.)
  - **Override**: Overrides the tracked device, to an arbitrarily selected tracked device.
  - **Comfort Mode**: Limits the rate at which your movement updates, reducing smoothness so that perceived motion starts to feel more like mini-teleports. Higher values reduce smoothness more.
  - **Force Bounds**: Forces the display of the chaperone bounds during Space Drag.
  - **Drag Multiplier**: Adds a Multiplier to the distance of your drag.
- **Move Space**: Allows users to move. (same as space drag but manual)
  - **X/Y/Z-Axis**: movement along the specific Axis
  - **0**: Shortcut to reset the current axis to 0 when clicked
  - **Lock X/Y/Z**: Locks the motion along the selected axis
- **Gravity**: Provides a gravity and momentum simulation to dynamically move your space offset.
  - **On/Off**: Current toggle state, Binds directly modify this.
  - **Gravity Strength**: Gravity simulation's downward acceleration in meters per second squared. Planet buttons provide quick settings for well known gravity strengths. Values can also be typed in directly.
  - **Save Momentum**: whether your momentum is saved between on/off toggles of gravity.
  - **Friction**: Slows down motion over time.
  - **Fling Strength**: adjusts the strength at which you "throw" yourself with space drag feature.
- **Height Toggle**: Toggle between zero and an offset for gravity floor height. If gravity is inactive the user is also moved to this offset. (Example: allows for quick switching between a seated and standing height.) Can be bound via SteamVr Input System.
  - **On/Off**: Current toggle state, Binds directly modify this.
  - **Height Offset**: The amount of the offset (+ is down.)
  - **Set From Y-Offset**: grabs the Y-Offset value from Offset Page.
- **Profiles**:
  - **Tracking Universe**: Current Tracking Universe
  - **Profile**: Offset profiles
  - **Delete Profile**: Delete selected profile
  - **New Profile**: Create New profile

## - Orient Page

<img src="docs/screenshots/OrientPage.png" width="800" alt="Orient Page">

- **Space Orient**: Allows Orienting your playspace by rotating your controller, Binds must be set via SteamVR Input system.
  - **Left/Right Hand/Custom**: Toggles functionality for selected bind/device (must be active in addition to binding via input system to work.)
  - **Override**: Overrides the tracked device, to an arbitrarily selected tracked device.
- **Adjust Orientation**:  Allows users to change their orientation. (same as space orient but manual)
  - **Roll/Pitch/Yaw**: Adjusts orientation Along selected Axis
  - **0**: Shortcut to reset the current axis to 0 when clicked
  - **Lock Roll/Pitch/Yaw**: Locks the orientation along the selected axis

## - Rotation Page

<img src="docs/screenshots/RotationPage.png" width="800" alt="Rotation Page">

- **Space Turn**: Allows rotating your playspace by rotating your controller. Binds must be set via SteamVR Input system.
  - **Left/Right Hand**: Toggles functionality (must be active in addition to binding via input system to work.)
  - **Comfort Mode**: Limits the rate at which your rotation updates, reducing smoothness so that perceived rotation starts to feel more like mini-snap-turns. Higher values reduce smoothness more.
  - **Force Bounds**: Forces the display of the chaperone bounds during Space Turn.
- **Bind Turn**:
  - **Snap Turn Angle**: Allows snap (instant) turning by the specified angle. Can type in values or use the preset buttons for angles that neatly divide 360 degrees. Must bind actions via SteamVR Input interface.
  - **Smooth Turn Rate**: Allows smooth turning by a percentage of a degree per frame. (i.e. 100% at 90fps is 90 degress/sec or 15 RPM)
  - **Open Bindings**: Opens binding interface
- **Rotate Space**: Rotates your Orientation manually by set amount.
- **Discrete Redirected Walking**: Automatically rotates your playspace when you get near a wall, by rotating the direction you're looking to be inside your playspace, parallel to a wall.
  - **On/Off**: current state, bind directly modifies this.
  - **HMD Icon**: displays when the feature is toggled on/off
  - **Use Corner Angle**: When already against a wall and reaching a corner, turn the angle of that corner rather than the angle of your headset to the wall (reccomended)
  - **Use Smooth Turn**: Toggles between a smooth turn and a snap turn.
  - **Activation Distance**: How far from the wall before Autoturn activates.
  - **Deactivation Distance**:  The minimum distance (activation + deactivation) you must be from the wall before autoturn will activate again.
  - **Turn Speed**: How fast you rotate in Degrees per second. Use more for a more comfortable experience, less for natural movement in social/physical VR games.
  - **Detangle Angle**: Settings attempting to keep your cord untangled while using the Auto-Turn feature.
    - **Min Rotations(deg)**: The amount of rotation before Auto-Turn starts to try and un-tangle your cord.
    - **Max Wall Angle(deg)**: When the angle of your headset to the wall is less than Max Wall Angle, it will turn you whichever way will start to untangle your cord. Otherwise it will turn you whichever way is closest. Set to '0' if you have a cordless setup 
- **Continuous Redirected Walking**: Adds rotation as you walk to turn you away from the nearest wall you're moving towards. At 'Imperceptable' and 'Slight' angles should be subtle enough to feel as if you're walking in a straight line, effectively making your playspace feel bigger. 
  - **On/Off**: Toggles Feature
  - **Imperceptable/Light/Strong/Extreme**: Preset radius's based on how the user may notice the redirection
  - **Radius**: Radius in meters of how big a circle would be drawn to keep you walking in a straight line inside a game.
- **View Ratchetting**: Steers you away from your nearest wall by rotating your world more than you turn in Real Life, based on head movements.
  - **Slider**: Amplification percent 0 = no amplification, .10 means 10% (direct input up to 1.0).

## - SteamVR Page

<img src="docs/screenshots/SteamVRPage.png" width="800" alt="SteamVR Page">

- **Misc**
  - **Timing Overlay**: Enables a simple Timing overlay, locked to HMD currently.
  - **Require HMD**: When un-checked disables SteamVR's requirement for an HMD
  - **No Fade to Grid**: When app goes non-responsive, you will not fade to grid.
  - **Allow Multiple Drivers**: Allows multiple Drivers to be loaded allowing multi-device setups (i.e. rift with vive trackers).
  - **System Button Binding**: Allows System Button to be bound and used in any app. (you will probably want to change the bindings in "VR Compositor")
  - **Disable Notifications**: Disables Notifications (pop-ups) while in VR.
  - **Controller Power Turns on SteamVR** Lighthouse Devices will start SteamVR when turned-on
- **Camera** (all checkboxes require restart)
  - **Enable Camera**: Enables Camera Features
  - **Show Camera on bounds collision**: Your camera view will replace your vr view as you near/exit chaperone/bounds
  - **Show Camera on controller**: Your camera view will pop up as an overlay on your controller
- **Per-Game Bindings**
  - **On/Off**: Enables Per App Binding Feature
  - **Application**: Application to set Per app Bindings
    - **Common Overlay App Keys** 
      - (default) [OVR Advanced Settings](https://store.steampowered.com/app/1009850/OVR_Advanced_Settings/) = steam.overlay.1009850
      -  [OVR Toolkit](https://store.steampowered.com/app/1068820/OVR_Toolkit/) = steam.overlay.1068820
      -  [XSOverlay](https://store.steampowered.com/app/1173510/XSOverlay/) = steam.overlay.1173510 
      -  [Desktop +](https://store.steampowered.com/app/1494460/Desktop/) = steam.overlay.1494460
      -  [fpsVR](https://store.steampowered.com/app/908520/fpsVR/) =  steam.overlay.908520
  - **Open Bindings**: another shortcut to the SteamVR Binding Menu
  - **Save Current Binding**:
    - **For Current Game**: Saves your current binding of the selected application for the currently running game.
    - **As Default**: Saves your current binding of the selected application to be used if no other bindings are found when a new game loads.
- **Game Bindings**: Options to export/import current game bindings to share easier will drop to same file as logs
  - **Import**: Imports the game binding for all controllers from log folder
  - **Export**: Exports the current in used binding (1 controller type)
  - **Open Bindings**: Shortcut to Bindings 
- **Lighthouse Device Pairing**: Opens up a prompt to bind specific Lighthouse devices (knuckles/tundra/vive trackers etc.) to specific dongles.
- **Restart SteamVR**: Restart SteamVR

## - Lighthouse Device Pairing Page

<img src="docs/screenshots/SteamVRPairPage.png" width="800" alt="SteamVR Pair Page">

 - **Status**: Will display "ready to pair", "pairing...", "success", or "Timeout" based on current status of pairing
 - **Dongles Used**: Displays the Number of Lighthouse/Watchman/SteamVR Dongles attached to the system, and amount currently in use.
 - **Refresh Device List**: Refreshes the list of attached devices
 - **Device Information**
   - **Device**: Displays type of device, and roles if any assigned
   - **Device ID**: Displays a unique ID for the Device this **IS NOT** the serial number, but an identifier of the Transmitter in the device.
   - **Dongle ID**: Unique ID for the radio of the dongle.
   - **Connected Dongle Type**: Displays whether the dongle is a headset dongle, Tundra Dongle, or a Standard Dongle (htc/flashed steam controller/Unknown)
   - **Pair**: Attempts to pair the device to the selected dongle.
   **Note:** Pairing mode varies per controller see [Pairing Cheat Sheet (text)](docs/pairing_guide.md).

## - Audio Page

<img src="docs/screenshots/AudioPage.png" width="800" alt="Audio Page">

 - **Output** Controls Audio Output
   - **Playback Device**: Allows to select the default playback device.
   - **Mirror Device**: Allows to select the mirror device, set its volume and to mute/unmute it.
 - **Voice** Controls Audio Input
   - **Microphone**: Allows to select the microphone device, set its volume and to mute/unmute it.
   - **Proximity Sensor Mutes/Unmutes Microphone**: Uses the HMD's proximity Sensor to mute the mic when it is removed from your head, PTT works with this feature, But you will be un-able to manually mute/un-mute your mic via icon.
 - **Push-to-Talk**: When push-to-talk is activated the microphone gets muted unless the Push To Talk action is activated.
  - **On/Off**: Enable/disable push-to-talk.
  - **Push-to-Mute**: Inverse push-to-talk. The Microphone is unmuted by default and muted when the keybind is pressed.
    - **NOTE**: Push-to-Talk must be turned on for this feature to work.
  - **Show Notification**: Shows a notification icon in the headset when the Push To Talk action is activated.

## - Video Page

<img src="docs/screenshots/VideoPage.png" width="800" alt="Video Page">

- **Brightness**: Allows Dimming of your view.
  - **On/Off**: Toggles The Dimming on/off.
  - **Brightness**: The amount of dimming.
  - **Note**: Does not necessarily reduce light output of HMD will vary based on panel type etc.
- **Color Adjustment**: Allows Adjusting of the Color of your display.
  - **<Color>**: Adjusts the Gain to adjust color. (This works for Valve Index, Vive, and Vive Pro) If your headset does not support gain adjustment please see **Use Overlay For Color**.
- **SuperSampling**: Adjusts application super sampling values (requires refresh of dashboard, and/or restart of SteamVR/OpenVR).
  - **Override**: allows user configureable amount different than recommended value.
- **Video Profiles**: allows Users to save their settings and apply quickly via a drop down menu.
- **Misc**:
  - **Motion Smoothing**: Enables/Disables Motion Smoothing.
  - **Advanced SS Filtering**: Enables/Disables Texture filtering to allow better textures at long distances. (default is on)
  - **Use Overlay for Color**: Use an Overlay for Color Adjustment rather than Gain (works with all HMD's, replaces Brightness and Color Adjustment)

<img src="docs/screenshots/VideoOverlay.png" width="600" alt="Overlay Override">

- **Brightness**: Same as regular.
- **Opacity**: Adjusts opacity of color overlay.
  - **On/Off**: Turns on/off Color Adjustment Overlay.
- **Color (Red/Green/Blue)**: Adjusts the overlay to adjust the color.

## - Chaperone Page

<img src="docs/screenshots/ChaperonePage.png" width="800" alt="Chaperone Page">

- **Profile**: Allows to apply/define/delete chaperone profiles that save geometry info, style info or other chaperone settings.
- **Boundaries**:
  - **Height**: Allows to configure the height of the chaperone bounds.
  - **Visibility**: Allows to configure the visibility of the chaperone bounds. 30% to 100% opacity.
  - **Fade Distance**: Allows to configure the distance at which the chaperone bounds are shown. (When set to 0 chaperone bounds are completely invisible.)
  - **Disable Chaperone**: Disables Chaperone by setting fade distance to 0.0.
  - **Force Bounds**: Force chaperone bounds always on.
  - **Play Space Maker**: Displays the outlines of the rectangle representing the playspace.
  - **Center Marker**: Displays a marker that represents the center of the playspace.
- **Rotate Orientation**: Rotates the orientation by a set amount.

<img src="docs/screenshots/ChaperoneAdditionalPage.png" width="800" alt="Chaperone Additional Page">

- **Chaperone Color**: Adjust the R, G, and B color channels of the chaperone.
  - **Hex**: Alternative input to select color by hex color code.
- **Misc:**
  - **Floor Bounds Always On**: Forces floor bounds to always show.
  - **Legacy Center Marker**: Old Center Marker, does not move with motion or indicate rotation.
  - **Reset Turn Counter**: Re-zero's turn counter for center marker turn indicators, based on current HMD orientation.
  - **Disable chaperone below height**: Disable chaperone if you are below a certain height.
  - **Chaperone Styles**: Adjust the appearance of the Chaperone.

<img src="docs/screenshots/ChaperoneWarningPage.png" width="800" alt="Chaperone Proximity Warning Settings Page">

- **Boundary Warnings**: Various Warnings to apply when you get close to the bounds
  - **Switch to Beginner Mode**: Switches the chaperone bound's style to beginner mode when the user's distance to the chaperone falls below the configured activation distance.
  - **Trigger Haptic Feedback**: The left and right controller start vibrating when the user's distance to the chaperone falls below the configured activation distance. (HMD or controllers can trigger)
  - **Audio Warning**: Plays an alarm sound when the user's distance to the chaperone falls below the configured activation distance.
    - **Loop Audio**: Whether the audio alarm should only be played once or in a loop.
    - **Loop Audio**: Modify audio volume as a function of the user's distance to the chaperone.
  - **Open dashboard**: Opens the dashboard when the user's distance to the chaperone falls below the configured activation distance. The idea is to pause the game (most single-player games auto-pause when the dashboard is shown) to give the user time for reorientation.
  - **Activation Distance**: how far away from teh walls the boundaries activate.
- **Reset**: Resets chaperone settings
- **Reload from Disk**: Reloads the chaperone bounds geometry from disk.
- **Proximity Warning Settings**: Opens a page that allows to configure several warning methods for when the user comes too close to the chaperone bounds.

## - Utilities Page

<img src="docs/screenshots/UtilitiesPage.png" width="800" alt="Utilities Page">

- **Space Fix:**
  - **Fix Floor** Allows you to fix the height of your floor. Just place one controller on your floor and press the button.
  - **Recenter Playspace** Besides fixing the floor height, also recenters the place space around the controller on the floor.
  - **Apply Space Settings Offsets as Center** Takes current values from Offsets page and re-caliberates center/rotation. **Caution** The reset function will then refer to this location as the new zero location, overriding the old zero location.
  - **Revert All Changes from This Session** Reverts the chaperone config back to the state it was in when launching vr. (This applies the Autosaved Profile from the Chaperone Tab).

- **Keyboard Utilities:** Some applications (mostly 2D-monitor applications with tackled-on/modded-in VR support) do not support the VR keyboard but require an actual physical keyboard for text input. This utilities allow to send emulated key strokes from VR keyboard input to such application to overcome this limitation. Does not work in desktop mode. Adding vrcDebug=true to [utilitiesSettings] in the OpenVRAdvancedSettings.ini will display some buttons for VRChat debug overlay keybinds. The "Keyboard Input" button works as described [here](docs/specs/Keyboard_Manager-Parser_Spec.md).
  - **Enter**
  - **Alt-Tab**
  - **Backspace**
  - **10x Backspace**
  - **Alt-Enter**
  - **Copy**
  - **Paste**
  - **Cut**
  - **Custom Key 1/2/3**: Configurable via ini file next to logs.
  - **Bindings**: shortcut to open Bindings

- **Alarm Clock:** Just a simple alarm clock so you don't miss important appointments. Does not work in desktop mode.
  - **Current Time**: Sets the current time.
  - **+1 Hour/-1 Hour/+5 Min/-5 Min**: Quick options to adjust the timing of the alarm

- **Media Control Keys:** Allows controlling a media player through the media keys. This is the same as having a keyboard with media keys and then pressing them. Should support most common media players.

- **Show Tracker Batteries** Shows an Overlay on Trackers depecting battery percentage

## - Statistics Page

<img src="docs/screenshots/StatisticsPage.png" width="800" alt="Statistics Page">

- **HMD Distance Moved**: Shows the distance the headset has moved on the xz-plane.
- **HMD Rotations**: Shows the number of rotations around the y-axis (Useful for untangling the cord).
- **Left Controller Max Speed**: Shows the max speed of the left controller.
- **Right Controller Max Speed**: Shows the max speed of the right controller.
- **Presented Frames**: Number of frames presented to the hmd in the currently running application.
- **Dropped Frames**: Number of frames dropped in the currently running application.
- **Reprojected Frames**: Number of frames reprojected in the currently running application.
- **Timed Out**: Number of times the currently running application timed out.
- **Reprojection Ratio**: Ratio of presented frames to reprojected frames.
- **Reset**: Reset's the stat for the specific row.

## - Settings Page

<img src="docs/screenshots/SettingsPage.png" width="800" alt="Settings Page">

- **Application Volume**:
- **Autostart:** Allows you to enable/disable auto start.
- **Desktop Mode**: An additional toggle to force OVRAS to start in desktop mode, this will override command line launch options.
- **Universe-Centered Rotation:** Causes Rotation to be applied to Universe Center Rather than HMD (Disables offsets automatically compensating to pivot at the HMD).
- **Enable Automatic Crash Recovery of Chaperone Config:** This applies the last good autosaved chaperone profile when starting up after not shutting down properly.
- **Disable Notification of Newer Version Availability**: This turns off the on start-up check for a new version. (You can refresh this to do a manual check.)
- **Exclusive Input Toggle**: This feature Enables Exclusive Input Mode, while in this mode you will only send OVRAS keybinds or App keybinds (OVRAS system keybinds will always work)
- **Hide Socials**: Hides the Youtube and Discord buttons if you don't want them.
- **Force Use SteamVR Chaperone**: This forces the Use of the chaperone system instead of native systems. (this also forces frame to use chaperone instead of it's on headset)
- **Auto Apply Chaperone Profile**: This feature automatically applies a chaperone profile on launch, this pairs well with the "Force Use SteamVR Chaperone" option.
- **Force Use SteamVR (Disable Oculus API)**: This feature is currently experimental, it should disable Oculus API preventing games with both SteamVR and Oculus API to only run as SteamVR
- **Disable App Vsync:** Allows setting a custom base update rate for Advanced Settings. (Might be useful on HMDs with very high or very low refresh rates).
- **Shutdown OVRAS** Shuts-Down Advanced Settings without closing out of VR.

# How to Compile

## Building on Windows

Full build instructions can be found [here](docs/building_for_windows.md).

## Building on Linux

Full build instructions can be found [here](docs/building_for_linux.md).

# Translations

Currently OVRAS supports the following languages, It will automatically be selected based on system language, or can be overwritten by selecting  in the bottom left.

- English
- Japanese (日本語)
- French (Français)
- Spanish (Español)
- Russian (русский)
- Chinese Simplified (简体中文)
- Chinese Traditional (繁體中文)

## Contributing Translations

OVRAS uses QT's translation system, and the translations need to be added to the action manifest.
Each Language has a .ts file in translations, as well as Action names in the action manifest to be translated.

### Modify Existing Translation

1. Open the `.ts` file in **Qt Linguist** (ships with QT or can be found [standalone](https://github.com/lelegard/qtlinguist-installers/releases/tag/v6.10.2))
2. Translate/modify entries in the `.ts` file
3. Modify the action manifest for the translation of the actions
4. Open a PR with only .ts and action manifest changed

### Adding a new language

1. Add the locale code to `I18N_TRANSLATED_LANGUAGES` in `CMakeLists.txt`.
2. Add the language to `languageModel` in `src/res/qml/common/mainwidget.qml`.
3. Build the `update_translations` target to generate the new `.ts` file:
   `cmake --build <build-dir> --target update_translations`
4. Translate, then open a PR.

### Guidelines

- **Keep string placeholders intact.** `%1`, `%2`, `%n` must appear in the translation;
  reorder them if necessary.
- **Don't translate** product names (OVR Advanced Settings, SteamVR, OpenVR, Vive, Index),
  or file paths.
- **Mind the length.** The UI is designed in part with fixed sizes, ideally focus on shorter translations if possible, if not please reach out, so accomadations can be made in the formatting.
- **Stay consistent** with SteamVR's own terminology in your language where possible.
- **Unknown/Uncertain leave it alone** If you don't know, leave it un-finished, or reach out and ask for clarification.
- **Translation is an Art not a Science** We do prefer already used terms by the community for the translations, and we also understand things cannot be translated perfectly in all cases, utilize best judgement.
- **AI translations** In line with our AI policy we **WILL NOT** at this time accept Machine Translations of any form.
- **Not All languages may be accepted** Working on exploring solutions here, but smaller languages probably will not be included in mainline builds, for upkeep and clutter reasons, suggestions on potential solutions is very much welcome.

# Notes:

- The center marker and the play space marker are provided by the chaperone subsystem, and therefore they will have the same color and visibility settings as the chaperone bounds.

- Application autostart can also be configured in the SteamVR menu (SteamVR->Settings->Applications->"Advanced Settings").

- You can modify the shutdown wait time when restarting SteamVR by opening restartvrserver.bat and changing the number behind "timeout /t" (unit is seconds).

- When Using Proximity Sensor Features while the Dashboard is up the action will not evaluate, so your mic will be muted, and some chaperone warnings won't work while dashboard is up.

# Common Issues:

- **Issue:** While using Trackers (additional devices besides controllers) Keybinds don't work.
  - **Cause:** Trackers can Assume controller roles, and prevent your controllers from working properly.
  - **Solution:** Assign Tracker Roles Via SteamVR Widget to anything besides `held-in-hand`
  
- **Issue:** Custom Key Presses Not Saving In file.
  - **Cause:** Key Presses Modified while Advanced Settings is running.
  - **Solution:** Only modify the settings file while VR/Advanced Settings is **not** running.

# License

This software is released under GPL 3.0, and other third-party Licenses

Icons are [Material Symbols](https://fonts.google.com/icons) by Google, used under the [Apache License 2.0](third-party/material-symbols/LICENSE-MATERIAL-SYMBOLS).

Japanese and Chinese text uses [Noto Sans CJK](https://github.com/notofonts/noto-cjk) by Google and Adobe, used under the [SIL Open Font License 1.1](third-party/noto-sans-cjk/LICENSE-NOTO-SANS-CJK).
