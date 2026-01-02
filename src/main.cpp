#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>

using namespace std;
namespace fs = std::filesystem;

string find_in_path(string command) {
    if (command.find('/') != string::npos) {
        if (fs::exists(command) && fs::is_regular_file(command)) {
            return command;
        }
        return "";
    }

    char* path_env = getenv("PATH");
    if (path_env == nullptr) return "";

    stringstream ss(path_env);
    string directory;
    while (getline(ss, directory, ':')) {
        if (directory.empty()) continue;
        fs::path full_path = fs::path(directory) / command;
        if (fs::exists(full_path) && fs::is_regular_file(full_path)) {
            return full_path.string();
        }
    }
    return "";
}

int main() {
    cout << unitbuf;
    cerr << unitbuf;

    while (true) {
        cout << "$ ";

        string input;
        if (!getline(cin, input)) break;
        if (input.empty()) continue;

        stringstream ss(input);
        vector<string> tokens;
        string word;
        while (ss >> word) {
            tokens.push_back(word);
        }

        if (tokens.empty()) continue;
        string cmd = tokens[0];

        // --- BUILTINS ---
        if (cmd == "exit") {
            break;
        } 
        else if (cmd == "echo") {
            for (size_t i = 1; i < tokens.size(); ++i) {
                cout << tokens[i] << (i == tokens.size() - 1 ? "" : " ");
            }
            cout << endl;
        } 
        else if (cmd == "type") {
            if (tokens.size() < 2) continue;
            string target = tokens[1];
            // Added "pwd" to the builtin check
            if (target == "echo" || target == "exit" || target == "type" || target == "pwd") {
                cout << target << " is a shell builtin" << endl;
            } else {
                string full_path = find_in_path(target);
                if (!full_path.empty()) {
                    cout << target << " is " << full_path << endl;
                } else {
                    cout << target << ": not found" << endl;
                }
            }
        } 
        else if (cmd == "pwd") {
            // Retrieve and print the current working directory
            cout << fs::current_path().string() << endl;
        }
        // --- EXTERNAL COMMANDS ---
        else {
            string full_path = find_in_path(cmd);
            if (!full_path.empty()) {
                pid_t pid = fork();
                if (pid == 0) {
                    vector<char*> c_args;
                    for (auto& s : tokens) c_args.push_back(&s[0]); 
                    c_args.push_back(nullptr);
                    execv(full_path.c_str(), c_args.data());
                    exit(1);
                } else if (pid > 0) {
                    int status;
                    waitpid(pid, &status, 0);
                }
            } else {
                cout << cmd << ": command not found" << endl;
            }
        }
    }
    return 0;
}