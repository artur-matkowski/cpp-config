
#include <iostream>
#include "Config.hpp"

int main(int argc, char** argv) {
    // Example param specs
    std::vector<ParamInitializer> paramSpecs = {
        ParamInitializer(INT, "int-Param", 10, "Some integer parameter"),
        ParamInitializer(STRING, "strParam", "default", "Some string parameter"),
        ParamInitializer(BOOL, "boolParam", false, "Some bool parameter"),
        ParamInitializer(FLAG, "flagParam", "Some flag parameter, passed without a value"),
        ParamInitializer(INT_VECTOR, "intList", std::vector<int>{1,2,3}, "Some int vector parameter"),
        ParamInitializer(STRING_VECTOR, "strList", std::vector<std::string>{"a","b","c"}, "Some string vector parameter")
    };

    std::string msg;
    // Suppose we have a default config file "myconfig.cfg"
    // The priority is: arguments > environment variables > config file
    // Set env variable before running: export STRPARAM="envValue"
    // or on Windows: set STRPARAM=envValue
    bool initSuccess = Config::Instance().ArgInit("myconfig.cfg", paramSpecs, argc, argv, &msg);
    if (!initSuccess) {
        std::cerr << msg << "\n";
        return 1;
    }

    if (Config::Instance().IsHelpPrintoutRequested()) {
        std::cout << Config::Instance().PrintHelp() << std::endl;
        return 0;
    }

    int intVal;
    Config::Instance().Get("int-Param", &intVal);
    std::cout << "intParam: " << intVal << "\n";

    std::string strVal;
    Config::Instance().Get("strParam", &strVal);
    std::cout << "strParam: " << strVal << "\n";

    bool boolVal;
    Config::Instance().Get("boolParam", &boolVal);
    std::cout << "boolParam: " << (boolVal ? "true":"false") << "\n";

    bool flagVal;
    Config::Instance().Get("flagParam", &flagVal);
    std::cout << "flagParam: " << (flagVal ? "true":"false") << "\n";

    std::vector<int> intVec;
    Config::Instance().Get("intList", &intVec);
    std::cout << "intList: ";
    for(auto i : intVec) std::cout << i << " ";
    std::cout << "\n";

    std::vector<std::string> strVec;
    Config::Instance().Get("strList", &strVec);
    std::cout << "strList: ";
    for(auto &s : strVec) std::cout << s << " ";
    std::cout << "\n";

    return 0;
}