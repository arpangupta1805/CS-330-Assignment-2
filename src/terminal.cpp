#include <iostream>
#include <string>
#include <vector>
#include <unistd.h>
#include <termios.h>
#include "history.cpp"
using namespace std;

class HistoryManager;
namespace AutoComplete {
    void getCompletions(const string& buffer, size_t cursorPos, string& outPrefix, string& outCommon, vector<string>& outMatches);
}
enum class ReadStatus { SUCCESS, EOF_RECEIVED, EXIT_REQUESTED, INTERRUPTED };
static struct termios g_orig_termios;
static bool g_raw_mode = false;

void terminal_disable_raw() {
    if (g_raw_mode && isatty(STDIN_FILENO)) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
        g_raw_mode = false;
    }
}

static bool terminal_enable_raw() {
    if (!isatty(STDIN_FILENO)) return false;
    if (g_raw_mode) return true;
    tcgetattr(STDIN_FILENO, &g_orig_termios);
    struct termios raw = g_orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag |=  OPOST;
    raw.c_cflag |=  CS8;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1; raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0) return false;
    g_raw_mode = true;
    return true;
}

static void refresh_line(const string& prompt, const string& buf, size_t pos) {
    cout << "\r\033[2K" << prompt << buf << flush;
    size_t back = buf.size() - pos;
    if (back > 0) cout << "\033[" << back << "D" << flush;
}


ReadStatus read_interactive_line(const string& prompt, string& outLine, HistoryManager& history) {
    if (!isatty(STDIN_FILENO) || !terminal_enable_raw()) {
        cout << prompt << flush;
        if (!getline(cin, outLine)) return ReadStatus::EOF_RECEIVED;
        return ReadStatus::SUCCESS;
    }

    string buffer;
    size_t cursorPos = 0;
    history.resetNavigation();
    refresh_line(prompt, buffer, cursorPos);
    vector<string> tabMatches;
    string tabPrefix;
    string tabBufferBase;
    size_t tabWordStart = 0;
    int tabIndex = -1;
    char c;
    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (c != '\t') {
            tabMatches.clear();
            tabIndex = -1;
        }

        if (c == 17) { 
            cout << "\n\r" << flush; terminal_disable_raw(); return ReadStatus::EXIT_REQUESTED;
        }
        if (c == 3) {
            cout << "^C\n\r" << flush; terminal_disable_raw(); return ReadStatus::INTERRUPTED;
        }
        if (c == 4) {
            if (buffer.empty()) {
                cout << "exit\n\r" << flush; terminal_disable_raw(); return ReadStatus::EOF_RECEIVED;
            } else if (cursorPos < buffer.size()) {
                buffer.erase(cursorPos, 1); refresh_line(prompt, buffer, cursorPos); continue;
            }
        }
        if (c == '\r' || c == '\n') {
            cout << "\n\r" << flush; outLine = buffer; terminal_disable_raw(); return ReadStatus::SUCCESS;
        }
        if (c == 127 || c == 8) {
            if (cursorPos > 0) { buffer.erase(--cursorPos, 1); refresh_line(prompt, buffer, cursorPos); }
            continue;
        }
        if (c == 12) {
            cout << "\033[H\033[J" << flush; refresh_line(prompt, buffer, cursorPos); continue;
        }
        if (c == 1) {
            cursorPos = 0; refresh_line(prompt, buffer, cursorPos); continue;
        }
        if (c == 5) {
            cursorPos = buffer.size(); refresh_line(prompt, buffer, cursorPos); continue;
        }
        if (c == 21) {
            buffer = buffer.substr(cursorPos); cursorPos = 0; refresh_line(prompt, buffer, cursorPos); continue;
        }
        if (c == 11) {
            buffer = buffer.substr(0, cursorPos); refresh_line(prompt, buffer, cursorPos); continue;
        }

        if (c == '\t') {
            if (!tabMatches.empty()) {
                tabIndex = (tabIndex + 1) % (int)tabMatches.size();
                const string& m = tabMatches[tabIndex];
                buffer = tabBufferBase;
                buffer.replace(tabWordStart, tabPrefix.size(), m);
                cursorPos = tabWordStart + m.size();
                refresh_line(prompt, buffer, cursorPos);
                continue;
            }

            string prefix, common;
            vector<string> matches;
            AutoComplete::getCompletions(buffer, cursorPos, prefix, common, matches);

            if (matches.empty()) {
                continue;
            }

            if (matches.size() == 1) {
                size_t ws = cursorPos - prefix.size();
                buffer.replace(ws, prefix.size(), matches[0]);
                cursorPos = ws + matches[0].size();
                if (matches[0].back() != '/') { buffer.insert(cursorPos, " "); cursorPos++; }
                refresh_line(prompt, buffer, cursorPos);
                continue;
            }

            if (common.size() > prefix.size()) {
                size_t ws = cursorPos - prefix.size();
                buffer.replace(ws, prefix.size(), common);
                cursorPos = ws + common.size();
                refresh_line(prompt, buffer, cursorPos);
                continue;
            }

            cout << "\n\r";
            for (size_t i = 0; i < matches.size(); ++i) {
                cout << matches[i] << "  ";
                if ((i+1) % 4 == 0) cout << "\n\r";
            }
            if (matches.size() % 4 != 0) cout << "\n\r";
            refresh_line(prompt, buffer, cursorPos);

            tabMatches   = matches;
            tabPrefix    = prefix;
            tabWordStart = cursorPos - prefix.size();
            tabBufferBase = buffer;
            tabIndex     = -1;
            continue;
        }

        if (c == '\033') {
            char seq[4] = {0};
            if (read(STDIN_FILENO, &seq[0], 1) <= 0) continue;
            if (read(STDIN_FILENO, &seq[1], 1) <= 0) continue;
            if (seq[0] == '[') {
                if (seq[1] >= '0' && seq[1] <= '9') {
                    if (read(STDIN_FILENO, &seq[2], 1) <= 0) continue;
                    if (seq[2] == '~') {
                        if (seq[1]=='3' && cursorPos < buffer.size()) { buffer.erase(cursorPos,1); refresh_line(prompt,buffer,cursorPos); }
                        else if (seq[1]=='1'||seq[1]=='7') { cursorPos=0; refresh_line(prompt,buffer,cursorPos); }
                        else if (seq[1]=='4'||seq[1]=='8') { cursorPos=buffer.size(); refresh_line(prompt,buffer,cursorPos); }
                    }
                } else {
                    switch (seq[1]) {
                        case 'A': { string cmd=buffer; if(history.navigatePrevious(cmd)){buffer=cmd;cursorPos=buffer.size();refresh_line(prompt,buffer,cursorPos);} } break;
                        case 'B': { string cmd=buffer; if(history.navigateNext(cmd)){buffer=cmd;cursorPos=buffer.size();refresh_line(prompt,buffer,cursorPos);} } break;
                        case 'C': if(cursorPos<buffer.size()){cursorPos++;refresh_line(prompt,buffer,cursorPos);} break;
                        case 'D': if(cursorPos>0){cursorPos--;refresh_line(prompt,buffer,cursorPos);} break;
                        case 'H': cursorPos=0; refresh_line(prompt,buffer,cursorPos); break;
                        case 'F': cursorPos=buffer.size(); refresh_line(prompt,buffer,cursorPos); break;
                    }
                }
            } else if (seq[0]=='O') {
                if (seq[1]=='H'){cursorPos=0;refresh_line(prompt,buffer,cursorPos);}
                else if(seq[1]=='F'){cursorPos=buffer.size();refresh_line(prompt,buffer,cursorPos);}
            }
            continue;
        }

        if (c >= 32 && c <= 126) {
            buffer.insert(cursorPos, 1, c); cursorPos++; refresh_line(prompt, buffer, cursorPos);
        }
    }

    terminal_disable_raw();
    return ReadStatus::EOF_RECEIVED;
}
