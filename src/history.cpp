#pragma once
#include <string>
#include <vector>
using namespace std;

class HistoryManager {
public:
    vector<string> entries;
    int currentIndex = -1;
    string savedLine;

    void add(const string& cmd) {
        if (cmd.empty()) return;
        if (!entries.empty() && entries.back() == cmd) { resetNavigation(); return; }
        entries.push_back(cmd);
        resetNavigation();
    }

    void resetNavigation() {
        currentIndex = static_cast<int>(entries.size());
        savedLine.clear();
    }

    bool navigatePrevious(string& line) {
        if (entries.empty()) return false;
        if (currentIndex == static_cast<int>(entries.size())) savedLine = line;
        if (currentIndex > 0) { currentIndex--; line = entries[currentIndex]; return true; }
        return false;
    }

    bool navigateNext(string& line) {
        if (entries.empty()) return false;
        if (currentIndex < static_cast<int>(entries.size()) - 1) {
            currentIndex++; line = entries[currentIndex]; return true;
        } else if (currentIndex == static_cast<int>(entries.size()) - 1) {
            currentIndex++; line = savedLine; return true;
        }
        return false;
    }

    const vector<string>& getHistory() const { return entries; }
    void clear() { entries.clear(); resetNavigation(); }
};
