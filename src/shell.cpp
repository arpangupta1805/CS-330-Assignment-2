#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <cerrno>
#include <unistd.h>
#include <limits.h>
#include <sys/wait.h>
#include <signal.h>
#include "history.cpp" 
#include "terminal.cpp" 
using namespace std;

string g_prev_dir;
vector<pid_t> g_active_children;
static int g_last_exit_code = 0;
static HistoryManager g_history;

namespace ShellParser {
    string trim(const string&);
    vector<string> tokenize(const string&);
}

namespace Builtins {
    bool isBuiltin(const string&);
    int  builtinCd(const vector<string>&);
    int  builtinPwd();
    int  builtinEcho(const vector<string>&);
    int  builtinKill(const vector<string>&);
    int  builtinHelp();
}

namespace Executor {
    int executeExternal(const vector<string>&);
}

void cleanup_all_children() {
    for (pid_t p : g_active_children) { if (p > 0) { kill(p, SIGTERM); kill(-p, SIGTERM); } }
    if (!g_active_children.empty()) {
        usleep(20000);
        for (pid_t p : g_active_children) {
            if (p > 0) { kill(p, SIGKILL); kill(-p, SIGKILL); int s; waitpid(p, &s, WNOHANG); }
        }
        g_active_children.clear();
    }
}

static void shell_signal_handler(int sig) {
    if (sig == SIGINT)                       { cout << "\n" << flush; }
    else if (sig == SIGTERM || sig == SIGQUIT) { cleanup_all_children(); _exit(0); }
}

static string get_prompt() {
    char cwd[PATH_MAX]; string cwdStr = "?";
    if (getcwd(cwd, sizeof(cwd))) cwdStr = cwd;
    const char* home = getenv("HOME");
    if (home) {
        string h = home;
        if (cwdStr == h) cwdStr = "~";
        else if (cwdStr.rfind(h + "/", 0) == 0) cwdStr = "~" + cwdStr.substr(h.size());
    }
    return "24110051:" + cwdStr + "$ ";
}

static int execute_command(const vector<string>& args, bool& shouldExit, int& exitCode) {
    if (args.empty()) return 0;
    const string& cmd = args[0];

    if (!Builtins::isBuiltin(cmd)) return Executor::executeExternal(args);

    if (cmd == "cd") return Builtins::builtinCd(args);
    if (cmd == "pwd") return Builtins::builtinPwd();
    if (cmd == "echo") return Builtins::builtinEcho(args);
    if (cmd == "kill") return Builtins::builtinKill(args);
    if (cmd == "help") return Builtins::builtinHelp();
    if (cmd == "clear") { cout << "\033[H\033[J" << flush; return 0; }
    if (cmd == "history") {
        const auto& h = g_history.getHistory();
        for (size_t i = 0; i < h.size(); ++i) cout << "  " << (i+1) << "  " << h[i] << "\n";
        return 0;
    }
    if (cmd == "exit") {
        exitCode = 0;
        if (args.size() > 1) { try { exitCode = stoi(args[1]); } catch(...) { exitCode = 2; } }
        shouldExit = true;
        return exitCode;
    }
    cerr << cmd << ": unknown builtin\n"; return 1;
}

int run_shell() {
    struct sigaction sa;
    sa.sa_handler = shell_signal_handler;
    sigemptyset(&sa.sa_mask); sa.sa_flags = SA_RESTART;
    sigaction(SIGINT,  &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGQUIT, &sa, nullptr);
    signal(SIGTSTP, SIG_IGN); signal(SIGTTIN, SIG_IGN); signal(SIGTTOU, SIG_IGN);

    cout << "<You can exit the shell using Ctrl+Q>" << endl;

    bool shouldExit = false; int exitCode = 0;

    while (!shouldExit) {
        string line;
        ReadStatus rs = read_interactive_line(get_prompt(), line, g_history);
        if (rs == ReadStatus::EXIT_REQUESTED || rs == ReadStatus::EOF_RECEIVED) break;
        if (rs == ReadStatus::INTERRUPTED) continue;

        string trimmed = ShellParser::trim(line);
        if (trimmed.empty()) continue;

        g_history.add(trimmed);
        vector<string> tokens = ShellParser::tokenize(trimmed);
        if (tokens.empty()) continue;

        g_last_exit_code = execute_command(tokens, shouldExit, exitCode);
    }
    
    cleanup_all_children();
    return exitCode;
}
