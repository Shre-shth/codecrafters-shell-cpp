#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <unistd.h>    // For fork(), execv()
#include <sys/wait.h>  // For waitpid()

using namespace std;
namespace fs = std::filesystem;

// Helper function to search for the command in the PATH directories
string find_in_path(string command) {
    // If the command already contains a path separator, don't search PATH
    if (command.find('/') != string::npos) {
        if (fs::exists(command) && fs::is_regular_file(command)) {
            return command;
        }
        return "";
    }

    char* path_env = getenv("PATH");
    if (path_env == nullptr) 
        return "";

    stringstream ss(path_env);
    string directory;

    // Standard shells search PATH from left to right and stop at the first match
    while (getline(ss, directory, ':')) {
        if (directory.empty()) continue;

        fs::path full_path = fs::path(directory) / command;

        if (fs::exists(full_path) && fs::is_regular_file(full_path)) {
            // Check if the file is executable
            auto perms = fs::status(full_path).permissions();
            bool is_executable = ((perms & fs::perms::owner_exec) != fs::perms::none ||
                                  (perms & fs::perms::group_exec) != fs::perms::none ||
                                  (perms & fs::perms::others_exec) != fs::perms::none);

            if (is_executable) {
                return full_path.string();
            }
        }
    }
    return "";
}

int main() {
    // Standard shells often need to flush output immediately for testers
    cout << unitbuf;
    cerr << unitbuf;

    while (true) {
        cout << "$ ";

        string input;
        if (!getline(cin, input)) break; // Handle EOF (Ctrl+D)

        if (input.empty()) continue;

        // Parse input into tokens (command and arguments)
        stringstream ss(input);
        vector<string> tokens;
        string word;
        while (ss >> word) {
            tokens.push_back(word);
        }

        if (tokens.empty()) continue;
        string cmd = tokens[0];

        // 1. Builtin: exit
        if (cmd == "exit") {
            break;
        } 
        // 2. Builtin: echo
        else if (cmd == "echo") {
            for (size_t i = 1; i < tokens.size(); ++i) {
                cout << tokens[i] << (i == tokens.size() - 1 ? "" : " ");
            }
            cout << endl;
        } 
        // 3. Builtin: type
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
        // 4. External Commands
        else {
            string full_path = find_in_path(cmd);
            if (!full_path.empty()) {
                pid_t pid = fork();

                if (pid == 0) {
                    // --- CHILD PROCESS ---
                    // Prepare arguments for execv: vector of char* ending with NULL
                    vector<char*> c_args;
                    for (auto& s : tokens) {
                        c_args.push_back(&s[0]); 
                    }
                    c_args.push_back(nullptr);

                    // execv uses the full path to the executable and the argument array
                    execv(full_path.c_str(), c_args.data());
                    
                    // If execv returns, it means execution failed
                    perror("execv");
                    exit(1);
                } 
                else if (pid > 0) {
                    // --- PARENT PROCESS ---
                    // Wait for the specific child process to finish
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