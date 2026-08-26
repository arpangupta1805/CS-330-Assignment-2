#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <unistd.h>
#include <limits.h>
#include <signal.h>
using namespace std;

extern string g_prev_dir;

static const map<string, int> SIGNAL_MAP = {
    {"SIGHUP", SIGHUP}, {"HUP", SIGHUP}, {"1", SIGHUP},
    {"SIGINT", SIGINT}, {"INT", SIGINT}, {"2", SIGINT},
    {"SIGQUIT", SIGQUIT}, {"QUIT", SIGQUIT}, {"3", SIGQUIT},
    {"SIGILL", SIGILL}, {"ILL", SIGILL}, {"4", SIGILL},
    {"SIGTRAP", SIGTRAP}, {"TRAP", SIGTRAP}, {"5", SIGTRAP},
    {"SIGABRT", SIGABRT}, {"ABRT", SIGABRT}, {"6", SIGABRT},
    {"SIGFPE", SIGFPE}, {"FPE", SIGFPE}, {"8", SIGFPE},
    {"SIGKILL", SIGKILL}, {"KILL", SIGKILL}, {"9", SIGKILL},
    {"SIGSEGV", SIGSEGV}, {"SEGV", SIGSEGV}, {"11", SIGSEGV},
    {"SIGPIPE", SIGPIPE}, {"PIPE", SIGPIPE}, {"13", SIGPIPE},
    {"SIGALRM", SIGALRM}, {"ALRM", SIGALRM}, {"14", SIGALRM},
    {"SIGTERM", SIGTERM}, {"TERM", SIGTERM}, {"15", SIGTERM},
    {"SIGCONT", SIGCONT}, {"CONT", SIGCONT},
    {"SIGSTOP", SIGSTOP}, {"STOP", SIGSTOP},
    {"SIGTSTP", SIGTSTP}, {"TSTP", SIGTSTP}
};

namespace Builtins {

bool isBuiltin(const string& cmd) {
    return cmd=="cd"||cmd=="pwd"||cmd=="echo"||cmd=="exit"||cmd=="kill"||cmd=="history"||cmd=="help"||cmd=="clear";
}

int builtinCd(const vector<string>& args) {
    char cwd[PATH_MAX] = {0};
    getcwd(cwd, sizeof(cwd));
    string target;

    if (args.size() <= 1 || args[1] == "~") {
        const char* home = getenv("HOME");
        if (!home) { cerr << "cd: HOME not set\n"; return 1; }
        target = home;
    } else if (args[1] == "-") {
        if (g_prev_dir.empty()) { cerr << "cd: OLDPWD not set\n"; return 1; }
        target = g_prev_dir;
        cout << target << "\n";
    } else if (args[1].rfind("~/", 0) == 0) {
        const char* home = getenv("HOME");
        if (!home) { cerr << "cd: HOME not set\n"; return 1; }
        target = string(home) + args[1].substr(1);
    } else {
        target = args[1];
    }

    if (chdir(target.c_str()) != 0) {
        cerr << "cd: " << target << ": " << strerror(errno) << "\n"; return 1;
    }
    if (cwd[0]) { g_prev_dir = cwd; setenv("OLDPWD", cwd, 1); }
    char newcwd[PATH_MAX];
    if (getcwd(newcwd, sizeof(newcwd))) setenv("PWD", newcwd, 1);
    return 0;
}

int builtinPwd() {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd))) { cout << cwd << "\n"; return 0; }
    cerr << "pwd: " << strerror(errno) << "\n"; return 1;
}

int builtinEcho(const vector<string>& args) {
    for (size_t i = 1; i < args.size(); ++i) {
        string arg = args[i];
        if (!arg.empty() && arg[0]=='$' && arg.size()>1) {
            const char* v = getenv(arg.substr(1).c_str());
            arg = v ? v : "";
        }
        cout << arg << (i+1 < args.size() ? " " : "");
    }
    cout << "\n"; return 0;
}

int builtinKill(const vector<string>& args) {
    if (args.size() < 2) {
        cerr << "kill: usage: kill <pid> [signal] or kill -<signal> <pid>\n"; return 1;
    }
    pid_t pid = 0; int sig = SIGTERM;

    auto parseSig = [&](const string& s) -> int {
        string up = s;
        transform(up.begin(), up.end(), up.begin(), ::toupper);
        auto it = SIGNAL_MAP.find(up);
        if (it != SIGNAL_MAP.end()) return it->second;
        try { return stoi(s); } catch(...) { return -1; }
    };

    if (args[1][0] == '-') {
        sig = parseSig(args[1].substr(1));
        if (sig < 0) { cerr << "kill: invalid signal: " << args[1] << "\n"; return 1; }
        if (args.size() < 3) { cerr << "kill: missing PID\n"; return 1; }
        try { pid = stoi(args[2]); } catch(...) { cerr << "kill: invalid PID: " << args[2] << "\n"; return 1; }
    } else {
        try { pid = stoi(args[1]); } catch(...) { cerr << "kill: invalid PID: " << args[1] << "\n"; return 1; }
        if (args.size() >= 3) {
            sig = parseSig(args[2]);
            if (sig < 0) { cerr << "kill: invalid signal: " << args[2] << "\n"; return 1; }
        }
    }

    if (kill(pid, sig) != 0) { cerr << "kill: (" << pid << ") - " << strerror(errno) << "\n"; return 1; }
    return 0;
}

int builtinHelp() {
    cout << "Custom Unix Shell [24110051]\n\n"
         << "Built-in commands:\n"
         << "  cd [dir]            Change directory (~, -, relative, absolute)\n"
         << "  pwd                 Print current working directory\n"
         << "  echo [args...]      Display text / environment variables\n"
         << "  kill <pid> [signal] Send signal to a process\n"
         << "  history             Display command history\n"
         << "  clear               Clear the terminal screen\n"
         << "  help                Display this help message\n"
         << "  exit [code]         Exit the shell\n\n"
         << "Keyboard Shortcuts:\n"
         << "  Left / Right        Move cursor in line\n"
         << "  Up / Down           Navigate command history\n"
         << "  Tab                 Auto-complete commands / files / dirs\n"
         << "  Ctrl+Q              Exit shell cleanly\n"
         << "  Ctrl+D              EOF exit / delete char\n"
         << "  Ctrl+C              Cancel current input line\n"
         << "  Ctrl+L              Clear terminal screen\n";
    return 0;
}

}
