#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
using namespace std;

namespace AutoComplete {

static bool is_dir(const string& path) {
    struct stat st;
    return (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode));
}

static string expand_tilde(const string& path) {
    if (path.empty() || path[0] != '~') return path;
    const char* home = getenv("HOME");
    if (!home) return path;
    if (path == "~") return string(home);
    if (path.size() > 1 && path[1] == '/') return string(home) + path.substr(1);
    return path;
}

string longestCommonPrefix(const vector<string>& v) {
    if (v.empty()) return "";
    string p = v[0];
    for (size_t i = 1; i < v.size(); ++i) {
        size_t j = 0;
        while (j < p.size() && j < v[i].size() && p[j] == v[i][j]) j++;
        p = p.substr(0, j);
        if (p.empty()) break;
    }
    return p;
}

static const vector<string> BUILTINS = {
    "cd","pwd","echo","exit","kill","history","help","clear"
};

void getCompletions(const string& buffer, size_t cursorPos,
                    string& outPrefix, string& outCommon, vector<string>& outMatches) {
    outMatches.clear();
    outCommon.clear();

    size_t start = cursorPos;
    while (start > 0 && buffer[start-1] != ' ' && buffer[start-1] != '\t') start--;
    outPrefix = buffer.substr(start, cursorPos - start);

    bool isFirst = true;
    for (size_t i = 0; i < start; ++i)
        if (buffer[i] != ' ' && buffer[i] != '\t') { isFirst = false; break; }

    if (isFirst && outPrefix.find('/') == string::npos) {
        // match builtins
        for (const auto& b : BUILTINS)
            if (b.rfind(outPrefix, 0) == 0) outMatches.push_back(b);
        // match executables in PATH
        const char* pathEnv = getenv("PATH");
        if (pathEnv) {
            stringstream ss(pathEnv);
            string dir;
            while (getline(ss, dir, ':')) {
                if (dir.empty()) dir = ".";
                DIR* dp = opendir(dir.c_str());
                if (!dp) continue;
                struct dirent* ent;
                while ((ent = readdir(dp)) != nullptr) {
                    string name = ent->d_name;
                    if (name == "." || name == "..") continue;
                    if (name.rfind(outPrefix, 0) == 0) {
                        string full = dir + "/" + name;
                        if (access(full.c_str(), X_OK) == 0 && !is_dir(full))
                            if (find(outMatches.begin(), outMatches.end(), name) == outMatches.end())
                                outMatches.push_back(name);
                    }
                }
                closedir(dp);
            }
        }
    } else {
        // file/directory completion
        string expanded = expand_tilde(outPrefix);
        string dirPath = ".", filePrefix = expanded, keepPrefix = "";

        size_t slash = outPrefix.find_last_of('/');
        if (slash != string::npos) {
            keepPrefix = outPrefix.substr(0, slash + 1);
            dirPath = expand_tilde(keepPrefix);
            filePrefix = expanded.substr(dirPath.size());
        }

        DIR* dp = opendir(dirPath.empty() ? "." : dirPath.c_str());
        if (dp) {
            struct dirent* ent;
            while ((ent = readdir(dp)) != nullptr) {
                string name = ent->d_name;
                if (name == "." || name == "..") continue;
                if (filePrefix.empty() && name[0] == '.') continue;
                if (!filePrefix.empty() && filePrefix[0] != '.' && name[0] == '.') continue;
                if (name.rfind(filePrefix, 0) == 0) {
                    string full = (dirPath == "." ? "" : dirPath + (dirPath.back()=='/'?"":"/")) + name;
                    string candidate = keepPrefix + name;
                    if (is_dir(full)) candidate += "/";
                    outMatches.push_back(candidate);
                }
            }
            closedir(dp);
        }
    }

    sort(outMatches.begin(), outMatches.end());
    outMatches.erase(unique(outMatches.begin(), outMatches.end()), outMatches.end());
    outCommon = longestCommonPrefix(outMatches);
}

}
