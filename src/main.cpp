#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
using namespace std;

int run_shell();   // defined in shell.cpp

int main() {
    pid_t pid = fork();
    if (pid < 0) { cerr << "Failed to fork shell process\n"; return 1; }

    if (pid == 0) {
        // Child: run the shell
        return run_shell();
    } else {
        // Parent: wait and ignore terminal signals
        signal(SIGINT,  SIG_IGN);
        signal(SIGTSTP, SIG_IGN);
        signal(SIGQUIT, SIG_IGN);

        int status = 0;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status))   return WEXITSTATUS(status);
        if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
        return 0;
    }
}
