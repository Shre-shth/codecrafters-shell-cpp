#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <unistd.h>    // For fork(), execv()
#include <sys/wait.h>  // For wait()

using namespace std;
namespace fs = std::filesystem;

string find_in_path(string command) {
    char* path_env = getenv("PATH");
    if (path_env == nullptr) return "";

    stringstream ss(path_env);
    string directory;
    while (getline(ss, directory, ':')) {
        fs::path full_path = fs::path(directory) / command;
        if (fs::exists(full_path)) {
            return full_path.string();
        }
    }
    return "";
}

int main() {
    // Ensure output is flushed immediately
    cout << unitbuf;
    cerr << unitbuf;

    while (true) {
        cout << "$ ";
        string input;
        if (!getline(cin, input)) break;

        // 1. Parse input into a vector of strings (tokens)
        stringstream ss(input);
        vector<string> tokens;
        string word;
        while (ss >> word) {
            tokens.push_back(word);
        }

        if (tokens.empty()) continue;

        string cmd = tokens[0];

        // 2. Handle Builtins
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
            if (target == "echo" || target == "exit" || target == "type") {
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
        // 3. Handle External Commands
        else {
            string full_path = find_in_path(cmd);
            if (!full_path.empty()) {
                // Create a child process
                pid_t pid = fork();

                if (pid == 0) {
                    // --- CHILD PROCESS ---
                    // Convert vector<string> to char* array for execv
                    vector<char*> c_args;
                    for (auto& s : tokens) {
                        c_args.push_back(&s[0]); 
                    }
                    c_args.push_back(nullptr); // Null terminator required by exec

                    execv(full_path.c_str(), c_args.data());
                    
                    // If execv returns, it means it failed
                    perror("execv");
                    exit(1);
                } 
                else if (pid > 0) {
                    // --- PARENT PROCESS ---
                    // Wait for the child to finish before showing the next prompt
                    int status;
                    waitpid(pid, &status, 0);
                } 
                else {
                    perror("fork");
                }
            } else {
                cout << cmd << ": command not found" << endl;
            }
        }
    }
    return 0;
}