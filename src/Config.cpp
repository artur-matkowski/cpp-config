
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <cstdlib> // for getenv
#include <iostream>
#include "Config.hpp"



ParamInitializer::ParamInitializer(ValueType type, const std::string& name, int intValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), intValue(intValue), tip(tip) {}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, float floatValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), floatValue(floatValue), tip(tip) {}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, bool boolValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), boolValue(boolValue), tip(tip) {}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, const char* stringValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), tip(tip)
{
    strncpy(this->stringValue, stringValue, sizeof(this->stringValue)-1);
    this->stringValue[sizeof(this->stringValue)-1] = '\0';
}
ParamInitializer::ParamInitializer(ValueType type, const std::string& name, std::vector<int> intValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), intVectorValue(std::move(intValue)), tip(tip) {}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, std::vector<float> floatValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), floatVectorValue(std::move(floatValue)), tip(tip) {}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, std::vector<bool> boolValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), boolVectorValue(std::move(boolValue)), tip(tip) {}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, std::vector<std::string> stringValue, const std::string& tip, bool argumentOnly)
    : type(type), name(name + ':'), argumentOnly(argumentOnly), tip(tip)
{
    for(unsigned int i=0; i<stringValue.size(); i++)
    {
        this->stringVectorValue.push_back(std::string(stringValue[i]));
    }
}

ParamInitializer::ParamInitializer(ValueType type, const std::string& name, const std::string& tip)
    : type(type), name(name + ':'), argumentOnly(false), tip(tip)
{
    // Zeroes the whole union, so a type other than FLAG passed here by mistake reads as an
    // empty default rather than as whatever was on the stack.
    memset(this->stringValue, 0, sizeof(this->stringValue));
}


ParamValue::ParamValue()
{
}


ParamValue::ParamValue(const ParamInitializer& initializer) {
    type = initializer.type;
    argumentOnly = initializer.argumentOnly;
    switch (type) {
        case INT:
            intValue = initializer.intValue;
            break;
        case FLOAT:
            floatValue = initializer.floatValue;
            break;
        case BOOL:
            boolValue = initializer.boolValue;
            break;
        case STRING:
            stringValue = std::string(initializer.stringValue);
            break;
        case INT_VECTOR:
            intVectorValue = std::move(initializer.intVectorValue);
            break;
        case FLOAT_VECTOR:
            floatVectorValue = std::move(initializer.floatVectorValue);
            break;
        case BOOL_VECTOR:
            boolVectorValue = std::move(initializer.boolVectorValue);
            break;
        case STRING_VECTOR:
            stringVectorValue = std::move(initializer.stringVectorValue);
            break;
        case FLAG:
            // Not copied from the initializer: a flag is false until something turns it on,
            // whichever constructor built the spec.
            boolValue = false;
            break;
    }
}

std::ostream* config_errorLog = &std::cerr;
std::ostream* config_warningLog = &std::cout;
std::ostream* config_infoLog = &std::cout;
std::ostream* config_debugLog = &std::cout;

void Config::SetStaticLogStreams(std::ostream& errorLog, std::ostream& warningLog, std::ostream& infoLog, std::ostream& debugLog)
{
    config_errorLog = &errorLog;
    config_warningLog = &warningLog;
    config_infoLog = &infoLog;
    config_debugLog = &debugLog;
}


Config& Config::Instance() {
    static Config instance;
    return instance;
}

template <typename T>
std::ostream& operator<<(std::ostream& os, const std::vector<T>& vec) {
    for (size_t i = 0; i < vec.size(); ++i) {
        os << vec[i];
        if (i < (vec.size() - 1)) os << ",";
    }
    return os;
}
template <>
std::ostream& operator<<(std::ostream& os, const std::vector<bool>& vec) {
    for (size_t i = 0; i < vec.size(); ++i)
    {
        bool value = vec[i];
        os << (value ? "true" : "false");
        if (i < (vec.size() - 1)) os << ",";
    }
    return os;
}


static std::vector<std::string> split(const std::string& s, const std::string& separator) {
    std::vector<std::string> output;
    std::string::size_type prev_pos = 0, pos = 0;

    while ((pos = s.find_first_of(separator, pos)) != std::string::npos) {
        std::string substring(s.substr(prev_pos, pos - prev_pos));
        if (!substring.empty()) {
            output.push_back(substring);
        }
        prev_pos = ++pos;
    }
    std::string lastSubstring(s.substr(prev_pos, pos - prev_pos));
    if (!lastSubstring.empty()) {
        output.push_back(lastSubstring);
    }

    return output;
}


template<typename T>
T convertTo(const std::string& input);

template<typename T>
std::vector<T> assign(const std::string& input) {
    std::vector<std::string> elements = split(input, ",");
    std::vector<T> tempVector;
    tempVector.reserve(elements.size());
    for (const auto& elem : elements) {
        T converted = convertTo<T>(elem);
        tempVector.push_back(std::move(converted));
    }
    return tempVector;
}


template<>
int convertTo<int>(const std::string& input) {
    return std::stoi(input);
}

template<>
float convertTo<float>(const std::string& input) {
    return std::stof(input);
}

template<>
bool convertTo<bool>(const std::string& input) {
    return input == "true" || input == "1";
}

template<>
std::string convertTo<std::string>(const std::string& input) {
    return input;
}


void Config::Init(const std::string& filePath, const std::vector<ParamInitializer>& paramSpecs) {
    parameters.clear();
    std::stringstream helpStream;
    helpStream << std::endl;
    helpStream << "\t--configpath ... - will force using of config at specific path\n\n";
    for (const auto& spec : paramSpecs) {
        parameters[spec.name] = ParamValue(spec);
        helpStream << "\t--" << spec.name;
        switch(spec.type)
        {
            case INT:
                helpStream << " (INT:" << spec.intValue << ") ";
                break;
            case FLOAT:
                helpStream << " (FLOAT:" << spec.floatValue << ") ";
                break;
            case BOOL:
                helpStream << " (BOOL:" << (spec.boolValue ? "true" : "false") << ") ";
                break;
            case STRING:
                helpStream << " (STRING:" << spec.stringValue << ") ";
                break;
            case INT_VECTOR:
                helpStream << " (INT_VECTOR:" << spec.intVectorValue << ") ";
                break;
            case FLOAT_VECTOR:
                helpStream << " (FLOAT_VECTOR:" << spec.floatVectorValue << ") ";
                break;
            case BOOL_VECTOR:
                helpStream << " (BOOL_VECTOR:" << spec.boolVectorValue << ") ";
                break;
            case STRING_VECTOR:
                helpStream << " (STRING_VECTOR:" << spec.stringVectorValue << ") ";
                break;
            case FLAG:
                helpStream << " (FLAG) ";
                break;
        };
        if(spec.argumentOnly)
            helpStream << " [argument only option] ";
        helpStream << spec.tip << "\n\n";
    }

    helpMessage = helpStream.str();

    *config_infoLog << "Reading config file from: " << filePath << std::endl;
    std::ifstream file(filePath, std::ios::binary);
    if (file) {
        std::string line;
        while (std::getline(file, line)) {
            if(line.empty()) continue;
            std::vector<std::string> words = split(line, ":");
            if (words.size() < 2) continue;
            std::string key = words[0] + ':';
            std::string value = "";
            for (size_t i = 1; i < words.size(); ++i) 
            {
                if (i > 1) 
                    value += ":";
                value += words[i];
            }
            if(parameters.find(key) == parameters.end()) continue;
            if(parameters[key].argumentOnly)
                continue;
            switch (parameters[key].type) {
                case INT:
                    parameters[key].intValue = std::stoi(value);
                    break;
                case FLOAT:
                    parameters[key].floatValue = std::stof(value);
                    break;
                case BOOL:
                    parameters[key].boolValue = (value == "true");
                    break;
                case STRING:
                    parameters[key].stringValue = value;
                    break;
                case INT_VECTOR:
                    parameters[key].intVectorValue = assign<int>(value);
                    break;
                case FLOAT_VECTOR:
                    parameters[key].floatVectorValue = assign<float>(value);
                    break;
                case BOOL_VECTOR:
                    parameters[key].boolVectorValue = assign<bool>(value);
                    break;
                case STRING_VECTOR:
                    parameters[key].stringVectorValue = assign<std::string>(value);
                    break;
                case FLAG:
                    parameters[key].boolValue = (value == "true");
                    break;
            }
        }
    } else {
        *config_warningLog << "Failed to read config file, creating a default one." << std::endl;
        std::ofstream outFile(filePath, std::ios::binary);
        for (const auto& param : parameters) {
            if(param.second.argumentOnly)
                continue;
            outFile << param.first;
            switch (param.second.type) {
                case INT:
                    outFile << param.second.intValue;
                    break;
                case FLOAT:
                    outFile << param.second.floatValue;
                    break;
                case BOOL:
                    outFile << (param.second.boolValue ? "true" : "false");
                    break;
                case STRING:
                    outFile << param.second.stringValue;
                    break;
                case INT_VECTOR:
                    outFile << param.second.intVectorValue;
                    break;
                case FLOAT_VECTOR:
                    outFile << param.second.floatVectorValue;
                    break;
                case BOOL_VECTOR:
                    outFile << param.second.boolVectorValue;
                    break;
                case STRING_VECTOR:
                    outFile << param.second.stringVectorValue;
                    break;
                case FLAG:
                    outFile << (param.second.boolValue ? "true" : "false");
                    break;
            }
            outFile << "\n";
        }
    }
}

bool Config::ArgInit(const std::string& filePath, const std::vector<ParamInitializer>& paramSpecs, int argc, char** argv, std::string* msg) {
    std::string configFile = filePath;
    bool ret = true;

    // Parse argv for --configpath and help
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--configpath" && i + 1 < argc) {
            configFile = argv[++i];
        }
        if (arg == "--help") {
            helpPrintoutRequested = true;
        }
    }

    Init(configFile, paramSpecs);

    // EnvInit - load environment variables
    EnvInit();

    // Override with arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg.substr(0, 2) == "--") {
            // The module's own two options, which are not parameters - so the lookup below
            // would report them as typos. --configpath takes its value here for the same
            // reason a parameter's is taken: a path beginning with "--" must not be judged
            // as an option.
            if (arg == "--configpath") {
                ++i;
                continue;
            }
            if (arg == "--help") {
                continue;
            }

            std::string paramName = arg.substr(2) + ':';
            if (parameters.find(paramName) == parameters.end()) {
                // Named rather than failed: it changed no value, so the program runs on its
                // defaults - and without this line a renamed option is silent, which is a
                // deployment running against the wrong value with nothing to say so.
                *config_warningLog << "Unknown option " << arg << " - try --help" << std::endl;
                continue;
            }
            ParamValue& param = parameters[paramName];

            // A flag is its own value. It must not take the next token, and being the last
            // token on the line is not a missing value - so this sits above that guard.
            if (param.type == FLAG) {
                param.boolValue = true;
                continue;
            }

            if (i + 1 >= argc) {
                *msg += "Missing value for parameter: " + arg + "\n";
                ret = false;
                continue;
            }

            std::string paramValue = argv[++i];
            switch (param.type) {
                case INT:
                    param.intValue = std::stoi(paramValue);
                    break;
                case FLOAT:
                    param.floatValue = std::stof(paramValue);
                    break;
                case BOOL:
                    param.boolValue = (paramValue == "true");
                    break;
                case STRING:
                    param.stringValue = paramValue;
                    break;
                case INT_VECTOR:
                    param.intVectorValue = assign<int>(paramValue);
                    break;
                case FLOAT_VECTOR:
                    param.floatVectorValue = assign<float>(paramValue);
                    break;
                case BOOL_VECTOR:
                    param.boolVectorValue = assign<bool>(paramValue);
                    break;
                case STRING_VECTOR:
                    param.stringVectorValue = assign<std::string>(paramValue);
                    break;
                case FLAG:
                    break; // handled above, before a value was consumed
            }
        }
    }

    return ret;
}

void Config::EnvInit() {
    // For each parameter, check if an environment variable exists
    for (auto& kv : parameters) {
        if (kv.second.argumentOnly) 
            continue;

        std::string envVarName = paramKeyToEnv(kv.first);
        const char* val = std::getenv(envVarName.c_str());
        if (!val) continue;
        std::string paramValue = val;
        ParamValue& param = kv.second;

        switch (param.type) {
            case INT:
                param.intValue = std::stoi(paramValue);
                break;
            case FLOAT:
                param.floatValue = std::stof(paramValue);
                break;
            case BOOL:
                param.boolValue = (paramValue == "true");
                break;
            case STRING:
                param.stringValue = paramValue;
                break;
            case INT_VECTOR:
                param.intVectorValue = assign<int>(paramValue);
                break;
            case FLOAT_VECTOR:
                param.floatVectorValue = assign<float>(paramValue);
                break;
            case BOOL_VECTOR:
                param.boolVectorValue = assign<bool>(paramValue);
                break;
            case STRING_VECTOR:
                param.stringVectorValue = assign<std::string>(paramValue);
                break;
            case FLAG:
                param.boolValue = (paramValue == "true");
                break;
        }
    }
}

// Convert param key "myparam:" to "MYPARAM"
std::string Config::paramKeyToEnv(const std::string& paramKey) {
    std::string key = paramKey;
    // Remove trailing colon
    if (!key.empty() && key.back() == ':')
        key.pop_back();
    // Convert to uppercase
    for (auto & c: key) c = toupper((unsigned char)c);
    // convert - to _
    for (auto & c: key)
        if (c == '-') c = '_';
    return key;
}

std::string Config::PrintHelp() {
    return helpMessage;
}


// Specializations of Get
template<>
bool Config::Get<int>(const std::string& key, int* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.intValue;
    return true;
}

template<>
bool Config::Get<float>(const std::string& key, float* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.floatValue;
    return true;
}

template<>
bool Config::Get<bool>(const std::string& key, bool* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.boolValue;
    return true;
}

template<>
bool Config::Get<std::string>(const std::string& key, std::string* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.stringValue;
    return true;
}

template<>
bool Config::Get<std::vector<int>>(const std::string& key, std::vector<int>* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.intVectorValue;
    return true;
}

template<>
bool Config::Get<std::vector<float>>(const std::string& key, std::vector<float>* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.floatVectorValue;
    return true;
}

template<>
bool Config::Get<std::vector<bool>>(const std::string& key, std::vector<bool>* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.boolVectorValue;
    return true;
}

template<>
bool Config::Get<std::vector<std::string>>(const std::string& key, std::vector<std::string>* value) {
    if (parameters.find(key + ':') == parameters.end()) {
        std::cerr << "Key not found: " << key << "\n";
        return false;
    }
    ParamValue& param = parameters[key + ':'];
    *value = param.stringVectorValue;
    return true;
}

