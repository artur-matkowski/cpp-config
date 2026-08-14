#pragma once
#include <string>
#include <unordered_map>
#include <vector>

enum ValueType { INT, FLOAT, STRING, BOOL, INT_VECTOR, FLOAT_VECTOR, BOOL_VECTOR, STRING_VECTOR, FLAG };

struct ParamInitializer
{
    ValueType type;
    std::string name;
    bool argumentOnly;
    union{
        int intValue;
        float floatValue;
        bool boolValue;
        char stringValue[512];
    };
    std::vector<int> intVectorValue;
    std::vector<float> floatVectorValue;
    std::vector<bool> boolVectorValue;
    std::vector<std::string> stringVectorValue;

    std::string tip;

    ParamInitializer(ValueType type, const std::string& name, int intValue, const std::string& tip, bool argumentOnly = false );
    ParamInitializer(ValueType type, const std::string& name, float floatValue, const std::string& tip, bool argumentOnly = false);
    ParamInitializer(ValueType type, const std::string& name, bool boolValue, const std::string& tip, bool argumentOnly = false);
    ParamInitializer(ValueType type, const std::string& name, const char* stringValue, const std::string& tip, bool argumentOnly = false);
    ParamInitializer(ValueType type, const std::string& name, std::vector<int> intValue, const std::string& tip, bool argumentOnly = false);
    ParamInitializer(ValueType type, const std::string& name, std::vector<float> floatValue, const std::string& tip, bool argumentOnly = false);
    ParamInitializer(ValueType type, const std::string& name, std::vector<bool> boolValue, const std::string& tip, bool argumentOnly = false);
    ParamInitializer(ValueType type, const std::string& name, std::vector<std::string> stringValue, const std::string& tip, bool argumentOnly = false);

    // A FLAG carries no value: its default is false, and there is no argument to say otherwise.
    // Deliberately the only 3-argument constructor - a 4th `argumentOnly` parameter would make
    // every existing ParamInitializer(STRING, name, "default", "tip") call ambiguous.
    ParamInitializer(ValueType type, const std::string& name, const std::string& tip);
};

struct ParamValue {
    ValueType type;
    bool argumentOnly;
    union {
        int intValue;
        float floatValue;
        bool boolValue;
    };
    std::string stringValue;
    std::vector<int> intVectorValue;
    std::vector<float> floatVectorValue;
    std::vector<bool> boolVectorValue;
    std::vector<std::string> stringVectorValue;

    ParamValue();
    ParamValue(const ParamInitializer& initializer);
};

class Config {
public:
    static Config& Instance();
    static void SetStaticLogStreams(std::ostream& errorLog, std::ostream& warningLog, std::ostream& info, std::ostream& debugLogLog);
    void Init(const std::string& filePath, const std::vector<ParamInitializer>& paramSpecs);
    bool ArgInit(const std::string& filePath, const std::vector<ParamInitializer>& paramSpecs, int argc, char** argv, std::string* msg);
    void EnvInit();

    template<typename T>
    bool Get(const std::string& key, T* value);

    std::string PrintHelp();
    bool IsHelpPrintoutRequested(){ return helpPrintoutRequested; }

private:
    std::unordered_map<std::string, ParamValue> parameters;
    std::string helpMessage;
    bool helpPrintoutRequested = false;
    std::string envToParamKey(const std::string& envName);
    std::string paramKeyToEnv(const std::string& paramKey);
};

