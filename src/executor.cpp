#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
using namespace std;

extern vector<pid_t> g_active_children;

namespace Executor {

int executeExternal(const vector<string>& args) {
    if (args.empty()) return 0;

    vector<char*> c_args;
    c_args.reserve(args.size() + 1);
    for (const auto& a : args) c_args.push_back(const_cast<char*>(a.c_str()));
    c_args.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0) { cerr << "fork error: " << strerror(errno) << "\n"; return 1; }

    if (pid == 0) {
        signal(SIGINT,  SIG_DFL); signal(SIGQUIT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL); signal(SIGTTIN, SIG_DFL);
        signal(SIGTTOU, SIG_DFL); signal(SIGCHLD,  SIG_DFL);

        execvp(c_args[0], c_args.data());
        if (errno == ENOENT) { 
            cerr << args[0] << ": command not found\n"; _exit(127); 
        }
        else if (errno == EACCES) { 
            cerr << args[0] << ": Permission denied\n"; _exit(126); 
        }
        else { 
            cerr << args[0] << ": " << strerror(errno) << "\n"; _exit(1); 
        }
    }

    struct sigaction ign, origInt, origQuit;
    memset(&ign, 0, sizeof(ign));
    ign.sa_handler = SIG_IGN;
    sigemptyset(&ign.sa_mask);
    sigaction(SIGINT,  &ign, &origInt);
    sigaction(SIGQUIT, &ign, &origQuit);

    g_active_children.push_back(pid);
    int status = 0;
    waitpid(pid, &status, 0);
    auto it = find(g_active_children.begin(), g_active_children.end(), pid);
    if (it != g_active_children.end()) g_active_children.erase(it);

    sigaction(SIGINT,  &origInt,  nullptr);
    sigaction(SIGQUIT, &origQuit, nullptr);

    if (WIFEXITED(status))   return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) {
        int s = WTERMSIG(status);
        if (s != SIGINT) cerr << "Process terminated by signal " << s << "\n";
        else cout << "\n";
        return 128 + s;
    }
    return 0;
}

} 
