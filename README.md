# OBS Utils

OBS Utils is a plugin for OBS Studio 33 that helps you organize the **Sources** dock. Group related sources with a shortcut, ungroup them when you need to edit them individually, and give long source lists some structure with named dividers.

[Download the latest release](https://github.com/SilvusTV/obs-plugin-utils/releases/latest) · [Suggest a feature](https://github.com/SilvusTV/obs-plugin-utils/issues/new?title=Feature%20request%3A%20) · [Browse issues](https://github.com/SilvusTV/obs-plugin-utils/issues)

## Features

| Action | How to use it |
| --- | --- |
| Group sources | Select at least two top-level sources and press **Ctrl+G**. |
| Ungroup sources | Select one or more top-level groups and press **Ctrl+Shift+G**. |
| Add a divider | Rename a source, group, or scene to `----` for a plain line or `-- Cameras --` for a titled divider. Scene dividers appear in list and grid modes. |

Grouping and ungrouping use OBS's **Undo** and **Redo** commands. In Studio Mode, they act on the preview scene. Dividers are visual markers in the Sources and Scenes docks. A scene divider spans the width of the dock and starts a new row of scenes in grid mode. Video output and controls keep working as usual.

Change the default shortcuts under **Settings → Hotkeys** by searching for **OBS Utils**. On macOS, the defaults use the physical **Control** key.

## Download and install

1. Download your platform's ZIP from the [latest release](https://github.com/SilvusTV/obs-plugin-utils/releases/latest). The release also includes `SHA256SUMS.txt` for verifying the downloads.
2. Close OBS, extract the ZIP, and copy the folder or bundle to the location below. Create the destination directory if needed.
3. Restart OBS and check that **OBS Utils** appears in the plugin manager.

| Platform | Copy from the ZIP | Destination |
| --- | --- | --- |
| Windows x64 | `obs-plugin-utils` folder | `%ProgramData%\obs-studio\plugins` |
| Windows x64, portable OBS | `obs-plugin-utils` folder | `plugins` inside the portable OBS installation root |
| macOS, Apple Silicon | `obs-plugin-utils.plugin` bundle | `~/Library/Application Support/obs-studio/plugins` |
| Linux x86_64, native OBS | `obs-plugin-utils` folder | `$XDG_DATA_HOME/obs-studio/plugins`, usually `~/.local/share/obs-studio/plugins` |

On Windows and Linux, the plugin's `.dll` or `.so` should sit directly next to its `data` folder inside `obs-plugin-utils`. To update, close OBS and replace the old folder or bundle. To uninstall, close OBS and remove it. Existing groups and source names stay in your scene collection. See the [installation guide (French)](docs/utilisation.md) for older plugin locations.

### Compatibility

Loading was verified on OBS Studio 33.0.3 in portable mode on Windows. The macOS and Linux packages compile and pass automated tests. In-app testing on those platforms is pending, and the macOS bundle is not notarized. The Linux ZIP targets native OBS installations.

## What should OBS Utils do next?

If organizing sources in OBS takes more clicks than it should, [open a feature request](https://github.com/SilvusTV/obs-plugin-utils/issues/new?title=Feature%20request%3A%20) and tell us what you would like to do. Ideas for shortcuts, group operations, and improvements to the Sources dock are welcome.

- Describe what you're trying to do and how you do it today.
- Tell us what you'd like OBS Utils to do differently. A real example from one of your scenes helps.
- If someone has already suggested a similar idea, add your use case to their issue.

[Report a bug](https://github.com/SilvusTV/obs-plugin-utils/issues/new?title=Bug%3A%20) with your OBS version, OS, plugin version, and steps to reproduce it. If you attach an OBS log, review it for personal information first.

## Development

See the [build and release guide (French)](docs/developpement.md) and the [OBS validation checklist (French)](docs/validation.md). Changes by version are recorded in the [changelog](CHANGELOG.md).

## License

[GNU General Public License, version 2 or later](LICENSE).
