# LeakedPasswordFinder

A Qt C++ desktop application that queries a leaked password database API to check if credentials have been compromised in data breaches.

## Features

- **Search leaked credentials**: Enter a username/email to search for compromised passwords
- **Interactive table display**: View results in a clean table format with email and password columns
- **Table operations**: Copy, cut, paste, delete, insert, and empty rows with full undo/redo support
- **Context menu**: Right-click access to all table operations
- **File operations**: Open and save data from/to files
- **Custom styling**: Modern dark theme with background image
- **Keyboard shortcuts**: Full keyboard support for all operations

## Screenshots

### Main Interface
![Home Screen](screenshots/home.png)
*Main application interface showing the search form and results table*

### Test Results
![Test Results](screenshots/test.png)
*Example of search results displaying compromised credentials*

## Technology Stack

- **Framework**: Qt 6.8.0 with C++17
- **Build System**: CMake
- **API**: ProxyNova Combination Database API
- **JSON**: nlohmann/json library
- **Network**: Qt Network module for HTTP requests

## Installation

### Pre-built Executable
The latest compiled executable is available in the [Releases](../../releases) section. Simply download `LeakedPasswordFinder.exe` and run it directly - no installation required!

## Building from Source

### Prerequisites
- Qt 6.8.0 or later with MinGW compiler
- CMake 3.16 or later
- C++17 compatible compiler

### Build Instructions

1. Clone the repository:
```bash
git clone <repository-url>
cd LeakedPasswordFinder
```

2. Create a build directory:
```bash
mkdir build
cd build
```

3. Configure with CMake:
```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
```

4. Build the project:
```bash
cmake --build .
```

The executable will be created in the build directory.

## Usage

1. **Launch the application**: Run `LeakedPasswordFinder.exe`
2. **Enter search criteria**: 
   - Username/Email: Enter the credential you want to check
   - Limit: Set the maximum number of results to retrieve
3. **Search**: Click the Submit button or press Enter
4. **View results**: Compromised credentials will appear in the table
5. **Manage data**: Use the context menu (right-click) to manipulate table data

### Table Operations

- **Insert**: Add new empty rows
- **Delete**: Remove selected rows
- **Empty**: Clear content from selected cells
- **Copy/Cut/Paste**: Standard clipboard operations
- **Undo/Redo**: Full action history support
- **Find**: Search within the table data

## File Structure

```
├── main.cpp              # Application entry point
├── mainwindow.h/.cpp     # Main window implementation
├── mainwindow.ui         # Qt Designer UI file
├── json.hpp              # nlohmann/json header-only library
├── resources.qrc         # Qt resource file
├── app_icon.rc           # Windows application icon resource
├── CMakeLists.txt        # CMake build configuration
├── images/               # Application icons and background
│   ├── app.ico          # Application icon
│   ├── background.jpg   # Main background image
│   └── *.png           # UI action icons
└── screenshots/         # Application screenshots
    ├── home.png        # Main interface
    └── test.png        # Example results
```

## API Information

This application uses the ProxyNova combination database API:
- **Endpoint**: `https://api.proxynova.com/comb`
- **Method**: GET
- **Parameters**:
  - `query`: Username/email to search for
  - `start`: Starting index (default: 0)
  - `limit`: Maximum number of results

## Privacy & Security

⚠️ **Important**: This tool is designed for educational and security research purposes only. Always ensure you have proper authorization before checking credentials, and handle any retrieved data responsibly.

## License

This project is provided as-is for educational purposes. Please respect data privacy laws and ethical guidelines when using this tool.

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for bugs and feature requests.
