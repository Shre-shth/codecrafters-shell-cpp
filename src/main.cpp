#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>
#include <cstdlib>

using namespace std;
namespace fs = std::filesystem;
// Helper function to search for the command in the PATH directories
string find_in_path(string command) {
    char* path_env = getenv("PATH");
    if (path_env == nullptr) 
      return "";

    stringstream ss(path_env);
    string directory;

    // PATH directories are typically separated by ':'
    while (getline(ss, directory, ':')) {
        fs::path full_path = fs::path(directory) / command;

        if (fs::exists(full_path)) {
            // Check if the file is executable by the owner, group, or others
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
  // Flush after every std::cout / std:cerr

  while(true){
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    std::cout << "$ ";

    string input;
    getline(std::cin, input);
    // if(cmd=="exit"){
    //   break;
    // }
    // else if(cmd.substr(0,4)=="echo"){
    //   cout<<cmd.substr(5)<<endl;
    // }
    // else if(cmd.substr(0,4)=="type"){
    //   if((cmd.substr(5)=="echo" || cmd.substr(5)=="exit" || cmd.substr(5)=="type")){
    //     cout<<cmd.substr(5)<<" is a shell builtin"<<endl;
    //   }
    //   else{
    //     cout<<cmd.substr(5)<<": not found"<<endl;
    //   }
    // }
    // else{
    //   cout << cmd << ": command not found" << endl;
    // }


    // Split input into command and argument (e.g., "type" and "echo")
    int first_space = input.find(' ');
    string cmd=input.substr(0, first_space);
    string arg=(first_space != string::npos) ? input.substr(first_space+1):"";

    if(cmd == "exit") {
        // Check if exit has an argument (like "exit 0"), but here we just break
        break;
    } 
    else if (cmd == "echo") {
        cout << arg << endl;
    } 
    else if (cmd == "type") {
        // 1. Check builtins
        if (arg == "echo" || arg == "exit" || arg == "type") {
            cout << arg << " is a shell builtin" << endl;
        } 
        else {
            // 2. Search for the argument in PATH
            string full_path = find_in_path(arg);
            if (!full_path.empty()) {
                cout << arg << " is " << full_path << endl;
            } else {
                cout << arg << ": not found" << endl;
            }
        }
    } 
    else {
        // 3. Handle external commands directly (e.g., just typing 'ls')
        string full_path = find_in_path(cmd);
        if (!full_path.empty()) {
            // In future stages, you will execute this file.
            // For now, we report if found or not.
            cout << cmd << ": command found at " << full_path << endl;
        } else {
            cout << cmd << ": command not found" << endl;
        }
    }
  }
}