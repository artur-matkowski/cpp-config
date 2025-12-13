# Module-cpp-config

A flexible and lightweight C++ configuration management library that supports multiple configuration sources with a clear priority system.

## Features

- **Multiple Configuration Sources**: Load configurations from:
  - Configuration files
  - Environment variables
  - Command-line arguments
- **Priority System**: Command-line arguments > Environment variables > Config file
- **Type-Safe**: Supports multiple data types:
  - Primitives: `int`, `float`, `bool`, `string`
  - Vectors: `std::vector<int>`, `std::vector<float>`, `std::vector<bool>`, `std::vector<std::string>`
- **Singleton Pattern**: Easy access to configuration throughout your application
- **Auto-Generated Help**: Automatically generates help messages from parameter specifications
- **Default Config Creation**: Automatically creates a default config file if none exists
- **Argument-Only Parameters**: Support for parameters that can only be set via command-line

## Installation

Simply copy the `Config.hpp` and `Config.cpp` files from the `src` directory into your project.

## Usage

### Basic Example

```cpp
#include "Config.hpp"

int main(int argc, char** argv) {
    // Define your configuration parameters
    std::vector<ParamInitializer> paramSpecs = {
        ParamInitializer(INT, "port", 8080, "Server port number"),
        ParamInitializer(STRING, "host", "localhost", "Server host address"),
        ParamInitializer(BOOL, "debug", false, "Enable debug mode"),
        ParamInitializer(INT_VECTOR, "allowed-ports", std::vector<int>{80, 443, 8080}, "List of allowed ports")
    };

    std::string errorMsg;
    bool success = Config::Instance().ArgInit("config.cfg", paramSpecs, argc, argv, &errorMsg);
    
    if (!success) {
        std::cerr << "Configuration error: " << errorMsg << std::endl;
        return 1;
    }

    // Check if help was requested
    if (Config::Instance().IsHelpPrintoutRequested()) {
        std::cout << Config::Instance().PrintHelp() << std::endl;
        return 0;
    }

    // Retrieve configuration values
    int port;
    Config::Instance().Get("port", &port);
    std::cout << "Server port: " << port << std::endl;

    std::string host;
    Config::Instance().Get("host", &host);
    std::cout << "Server host: " << host << std::endl;

    return 0;
}
```

### Configuration File Format

Configuration files use a simple `key:value` format:

```
port:8080
host:localhost
debug:true
allowed-ports:80,443,8080
```

### Environment Variables

Parameters can be set via environment variables. The library converts parameter names to uppercase and replaces hyphens with underscores:

```bash
export PORT=9000
export HOST=0.0.0.0
export DEBUG=true
export ALLOWED_PORTS=80,443,8080
```

### Command-Line Arguments

Override any configuration value using command-line arguments:

```bash
./myapp --port 9000 --host 0.0.0.0 --debug true
```

Special arguments:
- `--configpath <path>`: Specify a custom config file path
- `--help`: Display help message with all available parameters

### Parameter Types

The library supports the following parameter types:

| Type | Enum Value | Example Value | Vector Format |
|------|-----------|---------------|---------------|
| Integer | `INT` | `42` | `1,2,3,4` |
| Float | `FLOAT` | `3.14` | `1.1,2.2,3.3` |
| Boolean | `BOOL` | `true` or `false` | `true,false,true` |
| String | `STRING` | `"hello"` | `"a","b","c"` or `a,b,c` |

### Argument-Only Parameters

You can create parameters that can only be set via command-line arguments (not from config files or environment variables):

```cpp
ParamInitializer(BOOL, "verbose", false, "Enable verbose output", true)  // Last parameter = argumentOnly
```

### Custom Log Streams

Customize where the library outputs logs:

```cpp
std::ofstream logFile("config.log");
Config::SetStaticLogStreams(
    std::cerr,    // Error log
    std::cout,    // Warning log
    std::cout,    // Info log
    logFile       // Debug log
);
```

## API Reference

### Config Class (Singleton)

#### Static Methods

- `static Config& Instance()`: Get the singleton instance
- `static void SetStaticLogStreams(std::ostream& errorLog, std::ostream& warningLog, std::ostream& infoLog, std::ostream& debugLog)`: Set custom log streams

#### Member Methods

- `void Init(const std::string& filePath, const std::vector<ParamInitializer>& paramSpecs)`: Initialize with config file and parameter specifications
- `bool ArgInit(const std::string& filePath, const std::vector<ParamInitializer>& paramSpecs, int argc, char** argv, std::string* msg)`: Initialize with arguments support
- `void EnvInit()`: Load values from environment variables
- `template<typename T> bool Get(const std::string& key, T* value)`: Retrieve a configuration value
- `std::string PrintHelp()`: Get the auto-generated help message
- `bool IsHelpPrintoutRequested()`: Check if `--help` was passed

### ParamInitializer Constructors

```cpp
ParamInitializer(ValueType type, const std::string& name, int value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, float value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, bool value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, const char* value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, std::vector<int> value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, std::vector<float> value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, std::vector<bool> value, const std::string& tip, bool argumentOnly = false);
ParamInitializer(ValueType type, const std::string& name, std::vector<std::string> value, const std::string& tip, bool argumentOnly = false);
```

## Building the Test Example

```bash
cd tests
make
./test_config.out --help
./test_config.out --int-Param 42 --strParam "hello"
```

## Requirements

- C++11 or later
- Standard C++ library

## Configuration Priority

The library uses the following priority order (highest to lowest):

1. **Command-line arguments**: Values passed via `--parameter value`
2. **Environment variables**: Values from environment variables
3. **Config file**: Values from the configuration file
4. **Default values**: Initial values specified in `ParamInitializer`

## License

This project is open source. Please check with the repository owner for specific license terms.

## Contributing

Contributions are welcome! Please feel free to submit issues or pull requests.
