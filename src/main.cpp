#include <bits/stdc++.h>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <system_error>
#include <fcntl.h> // Required for open(), O_CREAT, etc.
#include <readline/readline.h>
#include <readline/history.h>
#include <cstring>
#include <set>
#include <bits/stdc++.h>

using namespace std;
namespace fs = std::filesystem;

vector<string>builtins={"echo","exit","pwd","type","cd","history"};


// 1. Generator function: returns one match at a time
char* command_generator(const char* text, int state) {
    static vector<string> matches;
    static size_t match_index;
    string partial(text);

    if (state == 0) {
        matches.clear();
        match_index = 0;
        int len = partial.length();

        // 1. Check Builtins
        for (const string& b : builtins) {
            if (b.substr(0, len) == partial) {
                matches.push_back(b);
            }
        }

        // 2. Check PATH for executables
        char* path_env = getenv("PATH");
        if (path_env) {
            stringstream ss(path_env);
            string dir;
            while (getline(ss, dir, ':')) {
                if (dir.empty() || !fs::exists(dir)) continue;

                try {
                    for (const auto& entry : fs::directory_iterator(dir)) {
                        string name = entry.path().filename().string();
                        // Check if filename starts with partial AND is a regular file
                        if (name.substr(0, len) == partial && fs::is_regular_file(entry.path())) {
                            // Check for execution permissions
                            auto perms = fs::status(entry.path()).permissions();
                            if ((perms & fs::perms::owner_exec) != fs::perms::none ||
                                (perms & fs::perms::group_exec) != fs::perms::none ||
                                (perms & fs::perms::others_exec) != fs::perms::none) {
                                matches.push_back(name);
                            }
                        }
                    }
                } catch (...) { /* Skip directories we can't read */ }
            }
        }

        // 3. Clean up duplicates and sort for a better UX
        sort(matches.begin(), matches.end());
        matches.erase(unique(matches.begin(), matches.end()), matches.end());
    }

    if (match_index < matches.size()) {
        return strdup(matches[match_index++].c_str());
    }

    return NULL;
}

// 2. Main completion function
char** my_completion(const char* text, int start, int end) {
    // rl_attempted_completion_over = 1 prevents Readline from 
    // falling back to default filename completion if we don't find a match.
    rl_attempted_completion_over = 1;
    return rl_completion_matches(text, command_generator);
}

vector<string>tokenizer(const string& input){
    vector<string>tokens;
    string curr_token;
    bool inSingleQuotes=0, inDoubleQuotes=0;
    bool token_started=0;

    for(int i=0;i<input.size();i++){
        char c=input[i];
        if(inSingleQuotes){
            if(c=='\''){
                inSingleQuotes=false;
            }
            else{
                curr_token+=c;
            }
        }
        else if(inDoubleQuotes){
            if(c=='"'){
                inDoubleQuotes=false;
            }
            else if(c=='\\'){
                if(i+1<input.size()){
                    char next=input[i+1];
                    if(next=='\\' || next=='$' || next=='\n' || next=='"'){
                        curr_token+=next;
                        i++;
                    }
                    else{
                        curr_token+=c;
                    }
                }
            }            
            else{
                curr_token+=c;
            }
        }
        else{
            if(c=='\''){
                inSingleQuotes=true;
                token_started=true;
            }
            else if(c=='\\'){
                if(i+1<input.size()){
                    char next=input[i+1];
                    curr_token+=next;
                    i++;
                    token_started=true;
                }
            }
            else if(c=='"'){
                inDoubleQuotes=true;
                token_started=true;
            }
            else if(c==' '){
                if(curr_token.length() || token_started){
                    tokens.push_back(curr_token);
                    curr_token.clear();
                    token_started=false;
                }
            }
            else{
                curr_token+=c;
                token_started=true;
            }
        }
    }
    if(token_started){
        tokens.push_back(curr_token);
    }
    return tokens;
}

// Helper to find the FIRST occurrence in PATH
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

    
    // Use getline with ':' to maintain the EXACT order provided by the OS
    while (getline(ss, directory, ':')) {
        if (directory.empty()) continue;

        fs::path full_path = fs::path(directory) / command;

        // is_regular_file is crucial to avoid matching directories with the same name
        if (fs::exists(full_path) && fs::is_regular_file(full_path)) {
            // Check for execution permissions
            auto perms = fs::status(full_path).permissions();
            bool is_executable = ((perms & fs::perms::owner_exec) != fs::perms::none ||
                                  (perms & fs::perms::group_exec) != fs::perms::none ||
                                  (perms & fs::perms::others_exec) != fs::perms::none);

            if (is_executable) {
                return full_path.string(); // Return immediately on first match
            }
        }
    }
    return "";
}

void execute_pipe(vector<string>& left_tokens, vector<string>& right_tokens) {
    int pipefds[2];
    if (pipe(pipefds) == -1) {
        perror("pipe");
        return;
    }

    pid_t pid1 = fork();
    if (pid1 == 0) {
        // --- CHILD 1 (LEFT COMMAND) ---
        dup2(pipefds[1], STDOUT_FILENO); // Redirect stdout to pipe write end
        close(pipefds[0]); // Close unused read end
        close(pipefds[1]); // Close original write end after dup

        string full_path = find_in_path(left_tokens[0]);
        vector<char*> args;
        for (auto& s : left_tokens) args.push_back(&s[0]);
        args.push_back(nullptr);
        
        execv(full_path.c_str(), args.data());
        exit(1);
    }

    pid_t pid2 = fork();
    if (pid2 == 0) {
        // --- CHILD 2 (RIGHT COMMAND) ---
        dup2(pipefds[0], STDIN_FILENO); // Redirect stdin to pipe read end
        close(pipefds[1]); // Close unused write end
        close(pipefds[0]); // Close original read end after dup

        string full_path = find_in_path(right_tokens[0]);
        vector<char*> args;
        for (auto& s : right_tokens) args.push_back(&s[0]);
        args.push_back(nullptr);
        
        execv(full_path.c_str(), args.data());
        exit(1);
    }

    // --- PARENT ---
    close(pipefds[0]); // Parent doesn't need the pipe
    close(pipefds[1]);
    waitpid(pid1, nullptr, 0);
    waitpid(pid2, nullptr, 0);
}

int main() {
    // Standard shells need immediate flushing for automated testers
    cout << unitbuf;
    cerr << unitbuf;

    rl_attempted_completion_function = my_completion;
    // This makes readline show all matches if there's more than one
    rl_bind_key('\t', rl_complete);

    char* hist_file=getenv("HISTFILE");
    if(hist_file){
        read_history(hist_file);
    }
    
    int history_synced_count = history_length; // Initialize at the start of main

    while (69) {
        char* raw_input = readline("$ ");

        if (!raw_input) break; // Handles Ctrl+D (EOF)

        string input(raw_input);
        
        // Add to history so UP/DOWN arrows work!
        if (!input.empty()) {
            add_history(raw_input);
        }

        // IMPORTANT: Free the memory allocated by readline
        free(raw_input);

        if (input.empty()) continue;
        // Parse input into tokens
        // stringstream ss(input);
        vector<string> tokens=tokenizer(input);

        if (tokens.empty()) continue;

        bool stdout_redirect = false;
        string stdoutfile;
        bool stderr_redirect=0;
        string stderrfile;
        bool stdoutapp_redirect=0;
        string stdoutappfile;
        bool stderrapp_redirect=0;
        string stderrappfile;

        for(auto i=0;i<tokens.size();i++){
            if(tokens[i]==">" || tokens[i]=="1>"){
                if(i+1<tokens.size()){
                    stdoutfile=tokens[i+1];
                    stdout_redirect=true;
                    tokens.erase(tokens.begin()+i,tokens.begin()+i+2);
                    i--;
                }
            }
            else if(tokens[i]=="2>"){
                if(i+1<tokens.size()){
                    stderrfile=tokens[i+1];
                    stderr_redirect=true;
                    tokens.erase(tokens.begin()+i,tokens.begin()+i+2);
                    i--;
                }
            }
            else if(tokens[i]==">>" || tokens[i]=="1>>"){
                if(i+1<tokens.size()){
                    stdoutapp_redirect=true;
                    stdoutappfile=tokens[i+1];
                    tokens.erase(tokens.begin()+i,tokens.begin()+i+2);
                    i--;
                }
            }
            else if(tokens[i]=="2>>"){
                if(i+1<tokens.size()){
                    stderrappfile=tokens[i+1];
                    stderrapp_redirect=1;
                    tokens.erase(tokens.begin()+i,tokens.begin()+i+2);
                    i--;
                }
            }
        }
        if (tokens.empty()) continue;
        string cmd=tokens[0];

        // ... after redirection parsing ...
        
        int pipe_idx = -1;
        for (int i = 0; i < tokens.size(); ++i) {
            if (tokens[i] == "|") {
                pipe_idx = i;
                break;
            }
        }

        if (pipe_idx != -1) {
            vector<string> left_cmd(tokens.begin(), tokens.begin() + pipe_idx);
            vector<string> right_cmd(tokens.begin() + pipe_idx + 1, tokens.end());
            execute_pipe(left_cmd, right_cmd);
            continue; // Go to next prompt
        }

        // ... rest of your command handling (builtins, etc.) ...
        // --- BUILTINS ---
        if (cmd=="exit") {
            char* hist_file=getenv("HISTFILE");
            if(hist_file){
                write_history(hist_file);
            }

            break;
        } 
        else if(cmd=="echo"){
            int saved_stdout = -1;
            int file_fd = -1;
            int stderr_file=-1;
            int stdoutapp_file=-1;
            int saved_stdoutapp=-1;
            int stderrapp_file=-1;
            int saved_stderrapp=-1;

            if (stdout_redirect) {
                file_fd = open(stdoutfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (file_fd < 0) {
                    cerr << "Failed to open file" << endl;
                    continue; 
                }
                saved_stdout = dup(STDOUT_FILENO); // Save terminal stdout
                dup2(file_fd, STDOUT_FILENO);      // Redirect stdout to file
                close(file_fd);
            }
            if(stderr_redirect){
                stderr_file=open(stderrfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if(stderr_file<0){
                    cerr<<"Failed to open stderr file"<<endl;
                    continue;
                }
                else{
                    close(stderr_file);
                }
                
            }
            if(stdoutapp_redirect){
                stdoutapp_file=open(stdoutappfile.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
                if(stdoutapp_file<0){
                    cerr<<"Failed to open the stdout append file"<<endl;
                    continue;
                }
                // else{
                //     close(stdoutapp_file);
                // }
                saved_stdoutapp=dup(STDOUT_FILENO);
                dup2(stdoutapp_file,STDOUT_FILENO);
                close(stdoutapp_file);
            }
            if(stderrapp_redirect){
                stderrapp_file=open(stderrappfile.c_str(),O_WRONLY | O_CREAT | O_APPEND, 0644);
                if(stderrapp_file<0){
                    cerr<<"Failed to open stderr append file"<<endl;
                    continue;
                }
                else {
                    close(stderrapp_file);
                }
            }

            for (size_t i = 1; i < tokens.size(); ++i) {
                cout << tokens[i] << (i == tokens.size() - 1 ? "" : " ");
            }
            cout << endl;

            if (stdout_redirect) {   //restore redirection 
                dup2(saved_stdout, STDOUT_FILENO);
                close(saved_stdout);
            }
            if(stdoutapp_redirect){
                dup2(saved_stdoutapp,STDOUT_FILENO);
                close(saved_stdoutapp);
            }
        }
        else if (cmd == "pwd") {
            // Retrieves absolute path from the OS
            cout << fs::current_path().string() << endl;
        }
        else if(cmd=="cd"){
            if(tokens.size()<2) continue;

            string path=tokens[1];

            if(path=="~"){
                char* home=getenv("HOME");
                if(home!=nullptr)
                    path=string(home);
            }
            error_code ec;
            if(fs::exists(path,ec) && fs::is_directory(path,ec)){
                fs::current_path(path,ec);
                if(ec){
                    cout<<"cd: "<<path<<": No such file or directory"<<endl;
                }
            }
            else{
                cout<<"cd: "<<path<<": No such file or directory"<<endl;
            }
        }
        else if (cmd == "type") {
            if (tokens.size() < 2) continue;
            string target = tokens[1];
            
            if (target == "echo" || target == "exit" || target == "type" || target == "pwd" || target=="cd" || target=="history") {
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
        else if(cmd=="history"){
            // history_base is the index of the first history element
            // history_length is the total number of items
            if(tokens.size()>2 && tokens[1]=="-r"){
                string file=tokens[2];
                // read_history(char*) appends the file content to the current history list
                if(read_history(file.c_str())!=0){
                    cerr<<"history: "<<file<<":No such file or directory"<<endl;
                }
            }
            else if(tokens.size()>2 && tokens[1]=="-w"){
                string file=tokens[2];
                if(write_history(file.c_str())!=0){
                    perror("write history error :)");
                }
            }
            else if(tokens.size()>2 && tokens[1]=="-a"){
                string file = tokens[2];
                // Calculate how many NEW items are in history since the last sync
                int new_items = history_length - history_synced_count;
                if (new_items > 0) {
                    // append_history(n, file) appends the LAST n lines to the file
                    if (append_history(new_items, file.c_str()) != 0) {
                        perror("history -a");
                    }
                    // Update the count so we don't append these same lines again later
                    history_synced_count = history_length;
                }
            }
            else{
                int limit=history_length;
                if(tokens.size()>1){
                    try{
                        limit=stoi(tokens[1]);
                    }
                    catch(...){
                        limit=history_length;
                    }
                }
                int start=max(0, history_length-limit);
                for(int i = start; i < history_length; i++){
                    // history_get(i + history_base) retrieves the entry
                    // The +1 in output is because history lists usually start at index 1
                    HIST_ENTRY *entry = history_get(i + history_base);
                    if (entry) {
                        cout << setw(5) << (i + 1) << "  " << entry->line << endl;
                    }
                }
            }
        }
        // --- EXTERNAL COMMANDS ---
        else {
            string full_path = find_in_path(cmd);
            if (!full_path.empty()) {
                pid_t pid = fork();

                if (pid == 0) {  //pid 0 is a child process
                    if(stdout_redirect){
                        int fd = open(stdoutfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if(fd<0){
                            perror("open stdout");
                            exit(1);
                        }
                        dup2(fd, STDOUT_FILENO);  //// This replaces the terminal (STDOUT 1) with our file (fd).
                        close(fd);
                    }
                    if(stderr_redirect){
                        int fd=open(stderrfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC , 0644);
                        if(fd<0){
                            perror("Open stderr");
                            exit(1);
                        }
                        dup2(fd,STDERR_FILENO);
                        close(fd);
                    }
                    if(stdoutapp_redirect){
                        int fd=open(stdoutappfile.c_str(),O_WRONLY | O_CREAT | O_APPEND, 0644);
                        if(fd<0){
                            perror("open stdout append");
                            exit(1);
                        }
                        
                        dup2(fd,STDOUT_FILENO);
                        close(fd);
                    }
                    if(stderrapp_redirect){
                        int fd=open(stderrappfile.c_str(), O_WRONLY | O_CREAT | O_APPEND,0644);
                        if(fd<0){
                            perror("open stderr append");
                            exit(1);
                        }
                        dup2(fd,STDERR_FILENO);
                        close(fd);
                    }
                    // CHILD PROCESS
                    vector<char*> c_args;
                    for (auto& s : tokens) c_args.push_back(&s[0]); 
                    c_args.push_back(nullptr);
                    
                    // The command 'execv' writes its output to FD 1. 
                    // Since we changed FD 1 to point to the file, the output goes to the file automatically!
                    execv(full_path.c_str(), c_args.data());
                    exit(1); 
                } 
                else if (pid > 0) {
                    // PARENT PROCESS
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