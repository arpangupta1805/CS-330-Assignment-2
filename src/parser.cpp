#include <string>
#include <vector>
#include <cctype>
#include <sstream>
using namespace std;

namespace ShellParser {

string trim(const string& str) {
    size_t start = 0;
    while (start < str.size() && isspace(static_cast<unsigned char>(str[start])))
        start++;
    if (start == str.size()) return "";
    size_t end = str.size() - 1;
    while (end > start && isspace(static_cast<unsigned char>(str[end])))
        end--;
    return str.substr(start, end - start + 1);
}

vector<string> tokenize(const string& input) {
    vector<string> tokens;
    string current;
    bool inSingle = false, inDouble = false, escaped = false;

    for (char c : input) {
        if (escaped) { current += c; escaped = false; continue; }
        if (c == '\\' && !inSingle) { escaped = true; continue; }
        if (c == '\'' && !inDouble) { inSingle = !inSingle; continue; }
        if (c == '"'  && !inSingle) { inDouble = !inDouble; continue; }

        if (isspace(static_cast<unsigned char>(c)) && !inSingle && !inDouble) {
            if (!current.empty()) { tokens.push_back(current); current.clear(); }
        } else {
            current += c;
        }
    }
    if (!current.empty()) tokens.push_back(current);
    return tokens;
}

}
