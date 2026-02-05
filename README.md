# Tooltip Translator for Unreal Engine

![Language](https://img.shields.io/badge/Language-C++-blue)
![Unreal Engine](https://img.shields.io/badge/Unreal_Engine-5.4+-313131?logo=unrealengine)
![License](https://img.shields.io/badge/License-MIT-green)
![Platform](https://img.shields.io/badge/Platform-Windows-blue)
[![Buy Me A Coffee](https://img.shields.io/badge/Buy_Me_A_Coffee-FFDD00?style=for-the-badge&logo=buy-me-a-coffee&logoColor=black)](https://buymeacoffee.com/dat1305)

Auto-translate Unreal Editor tooltips using Google Translate API. Perfect for non-English speaking developers who want to understand editor tooltips in their native language.

## Demo

https://github.com/DAT1305/TooltipTranslator/raw/main/demo.mp4

## Features

- **Auto Translation Mode**: Automatically translates tooltips after a short delay
- **Manual Translation Mode**: Press hotkey (default: Ctrl+T) to translate on demand
- **Inline Display**: Translation appears directly in the original tooltip
- **Smart Caching**: LRU cache system to minimize API calls
- **Customizable Settings**: Configure API key, languages, hotkey, and more
- **Support for Complex Tooltips**: Handles multi-line tooltips with proper text wrapping

## Requirements

- Unreal Engine 5.4 or later
- Google Cloud Platform account with Translation API enabled
- Google Translate API Key

## Installation

1. Clone or download this repository
2. Copy the `TooltipTranslator` folder to your project's `Plugins` directory
3. Restart Unreal Editor
4. Enable the plugin in Edit > Plugins > Search "Tooltip Translator"

## Getting Google Translate API Key

1. Go to [Google Cloud Console](https://console.cloud.google.com/)
2. Create a new project or select an existing one
3. Enable the Cloud Translation API
4. Create credentials (API Key)
5. Copy the API key for use in the plugin

## Configuration

1. Open Unreal Editor
2. Go to **Tools > Tooltip Translator Settings**
3. Configure the following:
   - **Enable Plugin**: Turn the plugin on/off
   - **Auto Translate**: Enable automatic translation or manual mode
   - **Translation Hotkey**: Set hotkey for manual translation (default: Ctrl+T)
   - **Google Translate API Key**: Paste your API key
   - **Target Language Code**: Set your language (e.g., vi, es, ja, zh-CN)
   - **Source Language Code**: Usually "en" for English
   - **Max Cache Size**: Number of translations to cache (default: 1000)
   - **Translation Delay**: Delay before auto-translation (default: 0.3s)

## Usage

### Auto Mode
1. Enable "Auto Translate" in settings
2. Hover over any UI element
3. Translation appears automatically after the delay

### Manual Mode
1. Disable "Auto Translate" in settings
2. Hover over any UI element
3. Press your configured hotkey (default: Ctrl+T)
4. Translation appears in the tooltip

## Supported Languages

Any language supported by Google Translate API. Common codes:
- `vi` - Vietnamese
- `es` - Spanish
- `fr` - French
- `de` - German
- `ja` - Japanese
- `ko` - Korean
- `zh-CN` - Chinese (Simplified)
- `zh-TW` - Chinese (Traditional)
- `ru` - Russian
- `pt` - Portuguese
- `it` - Italian

## Cache System

The plugin uses an LRU (Least Recently Used) cache to store translations:
- Reduces API calls for frequently seen tooltips
- Configurable cache size (default: 1000 entries)
- Automatically evicts oldest entries when full
- Cache persists during editor session

## Project Settings

Settings are stored in:
```
YourProject/Saved/Config/Windows/EditorPerProjectUserSettings.ini
```

Under section `[/Script/TooltipTranslator.TooltipTranslatorSettings]`

## Building from Source

1. Place the plugin in your project's `Plugins` folder
2. Right-click your `.uproject` file and select "Generate Visual Studio project files"
3. Open the solution in Visual Studio
4. Build the project

Or use Unreal Build Tool:
```bash
"<UE_PATH>/Engine/Build/BatchFiles/Build.bat" <ProjectName>Editor Win64 Development "<ProjectPath>/<ProjectName>.uproject" -plugin="<PluginPath>/TooltipTranslator.uplugin"
```

## Troubleshooting

### Translation not working
- Check your API key is correct
- Verify Translation API is enabled in Google Cloud Console
- Check your internet connection
- Look at Output Log for error messages

### Crash on editor close
- Update to latest version (fixed in recent builds)

### Tooltip text too long
- Plugin automatically wraps text and adds scrollbar
- Adjust window size in settings if needed

### Cache not working
- Check Max Cache Size setting
- Cache is cleared when editor restarts

## Performance

- Minimal performance impact on editor
- API calls are asynchronous (non-blocking)
- Cache system reduces network requests
- Only active when hovering over tooltips

## Privacy & Data

- Tooltip text is sent to Google Translate API
- No data is stored on external servers beyond Google's API
- Cache is local and temporary (cleared on editor restart)
- API key is stored locally in project settings

## License

MIT License - see [LICENSE](LICENSE) file for details.

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues.

## Support

For issues, questions, or feature requests, please open an issue on GitHub.

## Changelog

### Version 1.0
- Initial release
- Auto and Manual translation modes
- Inline tooltip display
- LRU cache system
- Customizable hotkey
- Support for complex multi-line tooltips
- Settings UI with API key configuration

## Credits

Developed for Unreal Engine developers who want to work in their native language.

## Disclaimer

This plugin requires a Google Cloud Platform account and may incur costs based on API usage. Please review Google's pricing for the Translation API.
