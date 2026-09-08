// Asserting tests for the FLAG value type, plus regressions on the types it sits beside.
//
// main.cpp next door is a demo: it prints values and always succeeds. This program fails.

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>

#include "Config.hpp"


static int& failureCount()
{
    static int failures = 0;
    return failures;
}

static void check(bool ok, const std::string& what)
{
    std::printf("%s  %s\n", ok ? "  ok  " : "  FAIL", what.c_str());
    if (!ok) {
        ++failureCount();
    }
}

static bool contains(const std::string& haystack, const std::string& needle)
{
    return haystack.find(needle) != std::string::npos;
}


// The four streams Config narrates on, in the order SetStaticLogStreams takes them: error,
// warning, info, debug. Config keeps them as raw pointers in globals that outlive main
// (Config.cpp:82-93), so a local would dangle; leaked on purpose.
static std::ostringstream* narration()
{
    static std::ostringstream* sinks = new std::ostringstream[4];
    return sinks;
}

static std::string warnings()
{
    return narration()[1].str();
}


// argv as main() gets it: mutable, NULL-terminated, argv[0] skipped by Config.
class Argv {
public:
    explicit Argv(const std::vector<std::string>& args) : storage(args)
    {
        for (unsigned int i = 0; i < storage.size(); ++i) {
            pointers.push_back(&storage[i][0]);
        }
        pointers.push_back(NULL);
    }

    int argc() const { return static_cast<int>(storage.size()); }
    char** argv() { return &pointers[0]; }

private:
    std::vector<std::string> storage;
    std::vector<char*> pointers;
};


static std::vector<ParamInitializer> specs()
{
    std::vector<ParamInitializer> out;
    out.push_back(ParamInitializer(FLAG, "flag-verbose", "presence alone sets it true"));
    out.push_back(ParamInitializer(FLAG, "flag-quiet", "a second flag, never passed"));
    // Declared through the bool constructor with a true default, which FLAG must ignore.
    out.push_back(ParamInitializer(FLAG, "flag-legacy", true, "a flag is false until turned on"));
    out.push_back(ParamInitializer(INT, "flag-port", 1111, "the value-bearing neighbour"));
    out.push_back(ParamInitializer(BOOL, "flag-enabled", false, "the value-bearing bool a flag is not"));
    out.push_back(ParamInitializer(STRING, "flag-host", "localhost", "regression probe"));
    out.push_back(ParamInitializer(FLOAT, "flag-scale", 1.5f, "regression probe"));
    out.push_back(ParamInitializer(INT_VECTOR, "flag-list", std::vector<int>(1, 7), "regression probe"));
    return out;
}

// paramKeyToEnv adds no prefix of its own, so a parameter named "port" is driven by an ambient
// PORT. Every name here is prefixed, and cleared, so the machine cannot fail this run.
static void clearParameterEnvironment()
{
    std::vector<ParamInitializer> all = specs();
    for (unsigned int i = 0; i < all.size(); ++i) {
        std::string env;
        for (unsigned int c = 0; c < all[i].name.size(); ++c) {
            char ch = all[i].name[c];
            if (ch == ':') continue;
            env += (ch == '-') ? '_' : static_cast<char>(toupper((unsigned char)ch));
        }
        unsetenv(env.c_str());
    }
}

static bool configInit(const std::string& path, const std::vector<std::string>& args, std::string* msg)
{
    Argv argv(args);
    msg->clear();
    return Config::Instance().ArgInit(path, specs(), argv.argc(), argv.argv(), msg);
}

static void writeFile(const std::string& path, const std::string& content)
{
    std::ofstream file(path.c_str());
    file << content;
}

static std::string readFile(const std::string& path)
{
    std::ifstream file(path.c_str());
    std::stringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

static bool flagValue(const char* key)
{
    bool value = false;
    Config::Instance().Get(key, &value);
    return value;
}


// ---- flag behaviour -------------------------------------------------------------------

static void flagDefaultsToFalse()
{
    std::puts("\nflag: a flag nobody passed is false");

    std::string msg;
    std::vector<std::string> args(1, "test");
    configInit("defaults.cfg", args, &msg);

    check(!flagValue("flag-verbose"), "the flag is false");
    check(!flagValue("flag-quiet"), "so is the one beside it");
}

static void flagPresenceSetsTrue()
{
    std::puts("\nflag: presence on the command line is what makes it true");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-verbose");
    configInit("presence.cfg", args, &msg);

    check(flagValue("flag-verbose"), "the flag passed is true");
    check(!flagValue("flag-quiet"), "the flag not passed stays false");
}

static void flagDoesNotConsumeTheNextToken()
{
    std::puts("\nflag: a flag does not eat the token after it");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-verbose");
    args.push_back("--flag-port");
    args.push_back("4444");
    configInit("consume.cfg", args, &msg);

    int port = 0;
    Config::Instance().Get("flag-port", &port);
    check(flagValue("flag-verbose"), "the flag is true");
    check(port == 4444, "and the option behind it still received its own value");

    // The hazard FLAG exists to remove: the same command line with a BOOL loses both values,
    // reports nothing, and leaves two parameters wrong.
    std::vector<std::string> asBool;
    asBool.push_back("test");
    asBool.push_back("--flag-enabled");
    asBool.push_back("--flag-port");
    asBool.push_back("4444");
    const bool ok = configInit("consume.cfg", asBool, &msg);

    bool enabled = true;
    port = 0;
    Config::Instance().Get("flag-enabled", &enabled);
    Config::Instance().Get("flag-port", &port);
    check(ok && msg.empty(), "a BOOL in that position reports no error");
    check(!enabled, "but it read \"--flag-port\" as its value, so it is false");
    check(port == 1111, "and 4444 was skipped as a bare token, leaving the default");
}

static void flagAsTheLastTokenIsNotAMissingValue()
{
    std::puts("\nflag: a flag at the end of the line is complete, not truncated");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-verbose");
    const bool ok = configInit("last.cfg", args, &msg);

    check(ok, "ArgInit succeeds");
    check(msg.empty(), "and reports no missing value");
    check(flagValue("flag-verbose"), "the flag is true");
}

static void flagIgnoresWhateverFollowsIt()
{
    std::puts("\nflag: a bare token after a flag is not its value");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-verbose");
    args.push_back("false");
    const bool ok = configInit("trailing.cfg", args, &msg);

    check(flagValue("flag-verbose"), "the flag is true - \"false\" did not turn it off");
    check(ok && msg.empty(), "and the stray token is discarded in silence");
}

static void flagDefaultIsFalseEvenWhenTheSpecSaysTrue()
{
    std::puts("\nflag: a true default handed to a flag is ignored");

    std::string msg;
    std::vector<std::string> args(1, "test");
    configInit("legacy.cfg", args, &msg);

    check(!flagValue("flag-legacy"),
          "declared through the bool constructor with true, it is still false");
}


// ---- the other two sources ------------------------------------------------------------

static void flagReadsTrueFromTheConfigFile()
{
    std::puts("\nflag: the config file drives a flag exactly as it drives a bool");

    writeFile("from-file.cfg", "flag-verbose:true\nflag-quiet:false\n");

    std::string msg;
    std::vector<std::string> args(1, "test");
    configInit("from-file.cfg", args, &msg);

    check(flagValue("flag-verbose"), "flag-verbose:true reads as true");
    check(!flagValue("flag-quiet"), "flag-quiet:false reads as false");
}

static void flagReadsFromTheEnvironment()
{
    std::puts("\nflag: the environment drives a flag, by the same exact-\"true\" rule");

    std::string msg;
    std::vector<std::string> args(1, "test");

    setenv("FLAG_VERBOSE", "true", 1);
    configInit("from-env.cfg", args, &msg);
    check(flagValue("flag-verbose"), "FLAG_VERBOSE=true is true");

    setenv("FLAG_VERBOSE", "1", 1);
    configInit("from-env.cfg", args, &msg);
    check(!flagValue("flag-verbose"), "FLAG_VERBOSE=1 is false, as it is for a scalar BOOL");

    unsetenv("FLAG_VERBOSE");
}

static void flagOnTheCommandLineBeatsAFalseFile()
{
    std::puts("\nflag: the command line still wins");

    writeFile("override.cfg", "flag-verbose:false\n");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-verbose");
    configInit("override.cfg", args, &msg);

    check(flagValue("flag-verbose"), "the flag beats the false in the file");
}

static void flagIsWrittenToAGeneratedConfigFile()
{
    std::puts("\nflag: a generated config file offers the flag as an editable line");

    std::string msg;
    std::vector<std::string> args(1, "test");
    configInit("generated.cfg", args, &msg);

    const std::string written = readFile("generated.cfg");
    check(contains(written, "flag-verbose:false"),
          "the flag appears with its false default, so the file can turn it on");
}

static void flagAppearsInTheHelpText()
{
    std::puts("\nflag: help names the type without inventing a value for it");

    std::string msg;
    std::vector<std::string> args(1, "test");
    configInit("help.cfg", args, &msg);

    const std::string help = Config::Instance().PrintHelp();
    check(contains(help, "flag-verbose"), "the flag is listed");
    check(contains(help, "(FLAG)"), "and marked (FLAG), with no operand shown");
}


// ---- regressions on the types FLAG sits beside ----------------------------------------

static void boolStillNeedsItsValue()
{
    std::puts("\nregression: BOOL is unchanged - it still takes a value");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-enabled");
    args.push_back("true");
    bool ok = configInit("bool.cfg", args, &msg);

    bool enabled = false;
    Config::Instance().Get("flag-enabled", &enabled);
    check(ok && enabled, "--flag-enabled true is true");

    std::vector<std::string> truncated;
    truncated.push_back("test");
    truncated.push_back("--flag-enabled");
    ok = configInit("bool.cfg", truncated, &msg);

    check(!ok, "and a BOOL as the last token still fails the init");
    check(contains(msg, "Missing value for parameter: --flag-enabled"),
          "naming the parameter that was left without one");
}

// ---- unrecognised options -------------------------------------------------------------

static void anUnknownOptionIsNamed()
{
    std::puts("\noption: an option matching no parameter is named, and does not fail the init");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-prot");
    args.push_back("8080");
    const bool ok = configInit("unknown.cfg", args, &msg);

    check(ok, "ArgInit still succeeds - an unrecognised option changed no value");
    check(msg.empty(), "and says nothing through msg, which is for a failed init");
    check(contains(warnings(), "--flag-prot"),
          "the warning stream names it, so a typo is not silent");

    int port = 0;
    Config::Instance().Get("flag-port", &port);
    check(port == 1111, "and the parameter it was a typo of keeps its default");
}

// The module's own options are not parameters, so the lookup that reports typos has to skip
// them or the module reports itself.
static void theModulesOwnOptionsAreNotTypos()
{
    std::puts("\noption: --configpath and --help are the module's, not unknown");

    writeFile("elsewhere.cfg", "flag-port:2468\n");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--configpath");
    args.push_back("elsewhere.cfg");
    args.push_back("--help");
    configInit("unused.cfg", args, &msg);

    int port = 0;
    Config::Instance().Get("flag-port", &port);
    check(port == 2468, "--configpath moved the file that was read");
    check(Config::Instance().IsHelpPrintoutRequested(), "--help was seen");
    check(!contains(warnings(), "Unknown option --configpath")
              && !contains(warnings(), "Unknown option --help"),
          "and neither was reported as an unknown option");
}

static void theOtherTypesStillParse()
{
    std::puts("\nregression: the value-bearing types are untouched");

    std::string msg;
    std::vector<std::string> args;
    args.push_back("test");
    args.push_back("--flag-port");
    args.push_back("8080");
    args.push_back("--flag-host");
    args.push_back("example.org");
    args.push_back("--flag-scale");
    args.push_back("2.5");
    args.push_back("--flag-list");
    args.push_back("4,5,6");
    configInit("types.cfg", args, &msg);

    int port = 0;
    std::string host;
    float scale = 0.0f;
    std::vector<int> list;
    Config::Instance().Get("flag-port", &port);
    Config::Instance().Get("flag-host", &host);
    Config::Instance().Get("flag-scale", &scale);
    Config::Instance().Get("flag-list", &list);

    check(port == 8080, "INT parses");
    check(host == "example.org", "STRING parses");
    check(scale > 2.4f && scale < 2.6f, "FLOAT parses");
    check(list.size() == 3 && list[0] == 4 && list[2] == 6, "INT_VECTOR parses");
}


int main()
{
    // Init writes a default config file whenever it cannot read one. Run somewhere disposable,
    // or a stray .cfg is left behind to shadow a default on every later run.
    char templ[] = "/tmp/config-flag-tests-XXXXXX";
    const char* dir = mkdtemp(templ);
    if (dir == NULL || chdir(dir) != 0) {
        std::perror("test_config: could not create a working directory");
        return 2;
    }

    clearParameterEnvironment();

    // Config narrates to std::cout by default; park that off this program's own output.
    std::ostringstream* sinks = narration();
    Config::SetStaticLogStreams(sinks[0], sinks[1], sinks[2], sinks[3]);

    flagDefaultsToFalse();
    flagPresenceSetsTrue();
    flagDoesNotConsumeTheNextToken();
    flagAsTheLastTokenIsNotAMissingValue();
    flagIgnoresWhateverFollowsIt();
    flagDefaultIsFalseEvenWhenTheSpecSaysTrue();

    flagReadsTrueFromTheConfigFile();
    flagReadsFromTheEnvironment();
    flagOnTheCommandLineBeatsAFalseFile();
    flagIsWrittenToAGeneratedConfigFile();
    flagAppearsInTheHelpText();

    boolStillNeedsItsValue();
    theOtherTypesStillParse();

    anUnknownOptionIsNamed();
    // Last: IsHelpPrintoutRequested is never cleared, so a --help anywhere above it would be
    // visible to every test that followed.
    theModulesOwnOptionsAreNotTypos();

    // Named individually rather than swept, so what this program made stays obvious.
    const char* made[] = {"defaults.cfg", "presence.cfg", "consume.cfg", "last.cfg",
                          "trailing.cfg", "legacy.cfg", "from-file.cfg", "from-env.cfg",
                          "override.cfg", "generated.cfg", "help.cfg", "bool.cfg", "types.cfg",
                          "unknown.cfg", "unused.cfg", "elsewhere.cfg"};
    for (unsigned int i = 0; i < sizeof(made) / sizeof(made[0]); ++i) {
        std::remove(made[i]);
    }
    if (chdir("/") == 0) {
        rmdir(dir);
    }

    std::printf("\nconfig FLAG tests: %s\n",
                failureCount() == 0 ? "all checks passed" : "FAILURES ABOVE");
    return failureCount() == 0 ? 0 : 1;
}
