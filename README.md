# About

This tool is designed to improve Windows users' experience by allowing them to manage their device and open their most used software with just a few mouse clicks.

# Compatibility

This tool was tested on Windows machines with the following versions:

- `Windows 11 Home`
- `Windows 8.1`

No test could be performed on a machine with `Windows  10` but it is deductible that the tool is supported on said machines. <br>
Regarding older versions of Windows, as far as I am aware the volume controlling functionalities (increase / decrease volume, mute / unmute) available in this tool use technologies supported from `Windows Vista` and newer versions (`Windows 7`, `Windows 8` and the ones named above), therefore it would be reasonable to guess that the tool might entirely work on `Windows Vista` and newer versions while it might partially work on older versions.

This tool is <ins>**NOT**</ins> supported on any other operating system.

# Download

You can download the [latest release](https://github.com/errrgiorgione/MouseTool/releases/tag/v2.0.1) through GitHub. To setup and run the tool please follow the following instructions:<br>

1. Unzip the downloaded folder in a path of your choice.
2. Open the folder and run `Mouse_Tool.exe`

To run it automatically at any next startup of your device, follow the following instructions: <br>

1. Open the folder and run `Mouse_Tool_Autostart.bat`, you will be prompted to give Administrator Privileges to the script
2. Type "I" (capital "i" letter) when prompted
3. Do not close the script until no successfull message will be printed on the Command Prompt

Once the `Mouse_Tool_Autostart.bat` script is run, `Mouse_Tool.exe` will be executed automatically at the next device's startups.
If you choose not to run the bat script, you will need to run the tool manually each time. <br>

As the bat script only start the tool at the next startups, it will not run the tool immediately after its own execution. To run the tool the first time you have two options:

- Run both the bat script and the tool's exe file (or vice versa, the order doesn't matter)
- Run the bat script and restart your device

### Where to download the tool

The path where you download the tool is not relevant and does not affect the execution of the tool as long as the path you choose is <ins>**NOT**</ins> a protected folder or has any custom or particular restriction.<br>

> [!IMPORTANT]
> It is important that the files and folders included in the download stay together in the <ins>**SAME**</ins> root folder, regardless of where it is located on the device

Keep in mind that if you run the bat script and then change the tool's root folder's location, you will have to re-run the bat script in order for it to update the old path with the new one. If this is not done, the tool will fail to start automatically at the next startup.

# Usage

Once the tool is running, you can call it by pressing the mouse wheel. If a mouse is not available, you can trigger it by pressing the touchpad with three fingers simultaneously by setting `Middle mouse button` in `Bluetooth & devices > Touchpad > Three-finger gestures > Taps`.<br><br>

<p align="center">
<img src="readme-assets/three-fingers-action.jpg" alt="three-fingers-option">
<p>
<br>

If the tool is not appearing on screen, check if it's running in the System Tray. For more informations about this read the [System Tray Icon section](#system-tray).

<br><br>
<a id="system-tray-screenshot-element"></a>

<p align="center" id="system-tray-screenshot-ui">
<img src="readme-assets/system-tray-screenshot.png" alt="system-tray-screenshot">
<p>
<br><br>

Once the tool is running and you called it, it will appear at the bottom center of the screen.

<p align="center" id="mouse-tool-ui-element">
<img src="readme-assets/mouse-tool-ui.png" alt="mouse-tool-ui-screenshot"/>
</p>
The tool's UI is made of two macro areas:

- The `Circle Buttons`, which includes the four central buttons that creates the circle at the center of the tool's UI
- The `Side Buttons`, which includes the six buttons located at the left and right sides of the central circle, three buttons per each side

### Circle Buttons

These are the buttons that run the softwares you choose. By default, these four buttons are set with some Windows predefined applications (clockwisely starting off the right side: `Control Panel`, `Calculator`, `File explorer`, `Notepad`). These default apps should be available by default on any Windows device, therefore they shouldn't trigger any error. If one or more of them are missing or the tool is unable to locate them at their default path, you will be notified (more details about this topic are available at the [Errors and Warnings section](#errors-and-warnings)).<br>
The softwares called by these buttons and the icons displayed in the tool's UI are not necessarily tied to each other. This means you can specify a software and select an icon of your liking to be displayed for that same button. <br><br>
As soon as you hover them with the cursor they will get highlighted with this default color `#ADD8E6`.<br>
When you click on them, the software assigned to the button you clicked will be run and the tool will automatically disappear and go back in background.

### Side buttons

These are buttons with predefined actions and predefined icons that can't be customised. When you hover on one of them, it will get highlighted with its own default colour. When you click on one of them, the predefined action will be performed and the tool will automatically disappear and go back in background.

| Button ID |             Action             | Default hover colour |
| :-------: | :----------------------------: | :------------------: |
|     5     |        Increase volume         |      `#ADD8E6`       |
|     6     |          Lower volume          |      `#ADD8E6`       |
|     7     |      Mute / Unmute volume      |      `#ADD8E6`       |
|     8     | Power off / Restart the device |      `#FB492D`       |
|     9     |   Open the virtual keyboard    |      `#556C74`       |
|    10     |       Call tool's editor       |      `#E5DE00`       |

<br>
The default hover colour can be customised per each button.<br>
It is also possible to customise the following options:

- How much you want `Button 5` and `Button 6` to increase / decrease the device's volume
- Wheter `Button 8` turns off or restarts the device
- Wheter `Button 8` is triggered by a single or a double click

### Battery status icon

As you might have noticed in the tool's picture, in the bottom right corner there is a battery icon. That indicates the actual power level of the device's battery. It can assume different values and each one of them has a different icon and a different meaning.

<table>
  <tr>
    <th>Icon</th>
    <th>Meaning</th>
    <th>Battery percentage</th>
  </tr>
  <tr>
    <td><img src="assets/battery/critical_battery_icon.ico" width="32" height="32"></td>
    <td>Critical battery level</td>
    <td>< 5%</td>
  </tr>
  <tr>
    <td><img src="assets/battery/low_battery_icon.ico" width="32" height="32"></td>
    <td>Low battery level</td>
    <td>< 33%</td>
  </tr>
  <tr>
    <td><img src="assets/battery/medium_battery_icon.ico" width="32" height="32"></td>
    <td>Medium battery level</td>
    <td>Between 33% and 66%</td>
  </tr>
  <tr>
    <td><img src="assets/battery/high_battery_icon.ico" width="32" height="32"></td>
    <td>High battery level</td>
    <td>> 66%</td>
  </tr>
  <tr>
    <td><img src="assets/battery/charging_battery_icon.ico" width="32" height="32"></td>
    <td>Battery is charging</td>
    <td>Battery level not specified</td>
  </tr>
  <tr>
    <td><img src="assets/battery/ac_power_icon.ico" width="32" height="32"></td>
    <td>No battery detected</td>
    <td></td>
  </tr>
  <tr>
    <td><img src="assets/battery/unknown_battery_icon.ico" width="32" height="32"></td>
    <td>Failed to retrieve battery's information</td>
    <td>Unknown</td>
  </tr>
</table>

<br>

# System Tray

As mentioned above, when the tool is running an icon in the System Tray appears. If you click on it, a menu with a few options will appear.

<p align="center">
<img src="readme-assets/system-tray-menu-screenshot.png" alt="system-tray-menu-screenshot">
</p>

The menu options run the following actions:

| Menu option's text | Action                                                                             |
| :----------------: | :--------------------------------------------------------------------------------- |
|    Call editor     | Equivalent to `Button 10`, opens the tool's editor                                 |
|    Reload tool     | Retrieve the saved information, already happens automatically at each saved change |
|     Close tool     | Kill the tool's background process                                                 |

<br>
<br>

# Tool's editor

The tool's editor (to which we will refer to as Editor from on) is the software that allows you to customise your tool. It can be opened by clicking on `Button 10` (see the [Mouse Tool picture](#mouse-tool-ui-element)) or by clicking on the tool's icon in the System Tray (see the [Mouse Tool's System Tray icon picture](#system-tray-screenshot-element)).

<p align="center">
<img src="readme-assets/editor-ui.png" alt="editor-ui-screenshot">
</p>

The picture above shows the Editor's UI. It mimics the Mouse Tool's UI at the bottom for an easier understanding of which part of the tool you're customising. Following [this scheme](#mouse-tool-ui-element), the Editor starts with `button 4` highlighted, meaning the information we are seeing belongs to that button. <br>
Not all buttons share the same inputs (same textboxes, same up and down elements, etc...) as not all buttons are customisable in the same way. Below is a table of what you can customise per each button.

| Button ID |   Macro area    | Software to open | Icon to display | Hover colour | Volume increase / decrease value |  Action  | Trigger  |
| :-------: | :-------------: | :--------------: | :-------------: | :----------: | :------------------------------: | :------: | :------: |
|     1     | `Circle Button` |     &#9989;      |     &#9989;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |
|     2     | `Circle Button` |     &#9989;      |     &#9989;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |
|     3     | `Circle Button` |     &#9989;      |     &#9989;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |
|     4     | `Circle Button` |     &#9989;      |     &#9989;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |
|     5     |  `Side Button`  |     &#10060;     |    &#10060;     |   &#9989;    |             &#9989;              | &#10060; | &#10060; |
|     6     |  `Side Button`  |     &#10060;     |    &#10060;     |   &#9989;    |             &#9989;              | &#10060; | &#10060; |
|     7     |  `Side Button`  |     &#10060;     |    &#10060;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |
|     8     |  `Side Button`  |     &#10060;     |    &#10060;     |   &#9989;    |             &#10060;             | &#9989;  | &#9989;  |
|     9     |  `Side Button`  |     &#10060;     |    &#10060;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |
|    10     |  `Side Button`  |     &#10060;     |    &#10060;     |   &#9989;    |             &#10060;             | &#10060; | &#10060; |

### Keep mouse wheel down option

There is also another option you might have noticed in the screenshot: the `Keep mouse wheel down` checkbox. This option is not tied to any specific button but rather to the tool itself. By default, the tool appears when you click on the mouse wheel and disappears when you click on the mouse wheel again or if you click on any of the tool's buttons. By ticking this option you can let the tool stay on screen only when the mouse wheel is down. This means that to use the tool you must keep the mouse wheel pressed and the tool will disappear as soon as you let the mouse wheel back up (or if you click on any of the tool's buttons).

Once you customised what you wanted, you can save the changes by clicking on the `Save changes` button. If the save was successfull, a popup window will notify you that the changes have been saved, at this point you can close the Editor. The changes made by the Editor will immediately be visible in the tool's UI and you will be able to use the tool with the new configuration options right away without any restart or performing any other action.
<br><br>

### Displayed icons

As you might have noticed in the screenshot, the path to the displayed icon was left empty. You are free to specify a `ICO file` in the icon path or to leave it empty, in the last case the tool will extract the icon of the software you specified and will display it. This functionality is available for the `Circle buttons` only.

> [!WARNING]
> It is <ins>**IMPORTANT**</ins> that the tool gets customised through its Editor <ins>**ONLY**</ins>, as any unexpected formatting of the configuration options or any broken data might cause unexpected behaviours.

# Errors and Warnings

The Mouse Tool and the Editor are indipendent softwares which means that it is possible that one might fail while the other works perfectly fine. If an error occurs in any of both, the user will be unable to use it and the error must be analyzed to understand what triggered it and how to fix it.<br>

Warnings are errors that do not block the software's execution entirely. If a warning occurs in the Mouse Tool, a yellow triangle will appear in the corner and some functionalities might not be available or work as intended. If the same warning occurs in the Editor, you will not be notified in any way but you might notice weird or unexpected behaviours.
In the example below, the path to `Notepad` was purposely incomplete, this caused an error in the Mouse Tool which couldn't load the icon of the software, to further signal the problem a yellow triangle appeared in the bottom left corner.

<p align="center" id="mouse-tool-error-ui-example-id">
<img src="readme-assets/mouse-tool-error-ui-example.png" alt="mouse-tool-error-ui-example-screenshot">
</p>

If something goes wrong during the execution of an action (e.g. while increasing the volume or opening a software) a warning popup window will appear and warn you that something didn't go as expected during the execution of the said action. Considering the [example shown above](#mouse-tool-error-ui-example-id), if we try to click on [`Button 4`](#mouse-tool-ui-element), the following popup will appear.
<br><br>

<p align="center">
<img src="readme-assets/warning-popup-example.png" alt="warning-popup-example-screenshot">
</p>

In case of any error or warning, both softwares write a log in a dedicated file. The logs written in this file can be used to track the error(s) and/or the warning(s) and fix whatever triggered it.

# AI usage

`Claude Sonnet 5.5` was used with medium level of effort, mostly to guide the project in the right direction and follow the standards, although the following files have been written by the AI either partially or entirely:

- [`volume.c`](tool/src/volume.c) and [`volume.h`](tool/include/volume.h), responsible for increasing, decreasing, muting and unmuting the volume. I added the error handling system, the remaining code is entirely AI-written
- [`Mouse_Tool_Autostart.bat`](/Mouse_Tool_Autostart.bat), responsible for setting up the tool to automatically run at the next startups (as explained in the [Download section](#download) of this README). I made no modifications to this file
