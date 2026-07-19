#include <iostream>
using namespace std;

// 1a.
#include <string>
#include <vector>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <csignal>
#include <cstring>
#include <cerrno>
#include <limits.h>
#include <fcntl.h>

// 1b.
vector<string> parse(const string &input) {
    vector<string> splits;

    istringstream stream(input);

    string split;
     
    while (stream >> split){
        splits.push_back(split);
    }
    return splits;
}


int main() {
    
    signal(SIGINT, SIG_IGN);
    
    // 1k-2.
    signal(SIGCHLD, SIG_IGN);

    string input;

    while(true) {
        cout << "mysh> " << flush;

        // 1c.
        if (!getline(cin, input)) {
            cout << endl;
            break;
        }

        // 1d.
        vector<string> args = parse(input);

        // 1j.
        bool contains_pipe = false;
        size_t pipeIdx = 0;

        for (size_t i = 0; i < args.size(); i++) {
            if (args[i] == "|") {
                contains_pipe = true;
                pipeIdx = i;
                break;
            }
        }

        
        if (contains_pipe) {
            int fd_pipe[2];
            
            vector<string> left(args.begin(), args.begin() + pipeIdx);
            vector<string> right(args.begin() + pipeIdx + 1, args.end());

            if (pipe(fd_pipe) == -1) {
                perror("mysh: pipe error | missing commands");
                continue;
            }

            if (left.empty() || right.empty()){
                perror("mysh: invalid pipe command");
                continue;
            }

            // left
            pid_t pid1 = fork();
            if (pid1 == 0){
                dup2(fd_pipe[1], STDOUT_FILENO);

                close(fd_pipe[0]);
                close(fd_pipe[1]);

                vector<char*> char_args;
                for (size_t i = 0; i < left.size(); i++){
                    if (left[i] == ">" || left[i] == ">>" || left[i] == "<") {
                        i++; 
                        continue;
                    }
                    char_args.push_back(const_cast<char*>(left[i].c_str()));
                }
                char_args.push_back(NULL);

                execvp(char_args[0], char_args.data());

                perror("mysh: left exec failed.");
                exit(1);
            }

            // right
            pid_t pid2 = fork();
            if (pid2 == 0){
                dup2(fd_pipe[0], STDIN_FILENO);

                close(fd_pipe[0]);
                close(fd_pipe[1]);

                vector<char*> char_args;
                for (size_t i = 0; i < right.size(); i++){
                    if (right[i] == ">" || right[i] == ">>" || right[i] == "<") {
                        i++; 
                        continue;
                    }
                    char_args.push_back(const_cast<char*>(right[i].c_str()));
                }
                char_args.push_back(NULL);

                execvp(char_args[0], char_args.data());

                perror("mysh: right exec failed.");
                exit(1);
            }

            close(fd_pipe[0]);
            close(fd_pipe[1]);
            
            waitpid(pid1, NULL, 0);
            waitpid(pid2, NULL, 0);

            continue;
        }

        // 1k.
        bool contains_background = false;
        size_t ampersandIdx = 0;

        for (size_t i = 0; i < args.size(); i++) {
            if (args[i] == "&") {
                contains_background = true;
                ampersandIdx = i;
                break;
            }
        }
        
        if (contains_background) {
            args.erase(args.begin() + ampersandIdx);
        }

        // 1d. (continued)
        if (args.empty()) {
            continue;
        }

        if (args[0] == "exit") {
            break;
        }

        // 1e.
        if (args[0] == "pwd") {
            char cwd[PATH_MAX];
            if (getcwd(cwd, sizeof(cwd)) != NULL) {
                cout << cwd << endl;
            } else {
                perror("mysh (error): error printing working directory (pwd)");
            }
            continue;
        }

        // 1f.
        if (args[0] == "cd") {
            if (args.size() < 2 ) {
                cout << "mysh (error): may be missing an argument" << endl;
            }
            else if (chdir(args[1].c_str()) != 0) {
                    perror("msh (error): path may not exist");
                }
        continue;
        }

        // 1g.
        pid_t pid = fork();

        if (pid < 0) {
            perror("mysh: fork error");
            continue;
        }


        // 1h.
        if (pid == 0) {

            signal(SIGINT, SIG_DFL);

            // 1i.
            for (size_t i = 0; i < args.size(); i++){
                if (args[i] == ">"){
                    
                    if (i+1 >= args.size()){
                        perror("mysh: command out of bounds");
                        return 1;
                    }
                    
                    int fd = open(args[i+1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    
                    if (fd == -1) {
                        perror("mysh: error opening/creating file");
                        return 1;
                    }
                    
                    // write(fd, args[i-1].c_str(), args[i-1].size());
                    
                    if(dup2(fd, STDOUT_FILENO) == -1) {
                        perror("mysh: dup2 failed");
                        return 1;
                    }
                    
                    close(fd);
                }

                // 1i-2.
                else if (args[i] == ">>") {
                    if (i+1 >= args.size()){
                        perror("mysh: command out of bounds");
                        return 1;
                    }
                    
                    int fd = open(args[i+1].c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
                    
                    if (fd == -1) {
                        perror("mysh: error opening/creating file");
                        return 1;
                    }
                                        
                    if(dup2(fd, STDOUT_FILENO) == -1) {
                        perror("mysh: dup2 failed");
                        return 1;
                    }
                    
                    close(fd);
                }

                // 1i-3.
                else if (args[i] == "<") {
                    if (i+1 >= args.size()){
                        perror("mysh: command out of bounds");
                        return 1;
                    }
                    
                    int fd = open(args[i+1].c_str(), O_RDONLY);
                    
                    if (fd == -1) {
                        perror("mysh: error opening/creating file");
                        return 1;
                    }
                                        
                    if(dup2(fd, STDIN_FILENO) == -1) {
                        perror("mysh: dup2 failed");
                        return 1;
                    }
                    
                    close(fd);
                }
            }
            
            vector<char*> char_args;
            for (size_t i = 0; i < args.size(); i++) {

                if (args[i] == ">" || args[i] == ">>" || args[i] == "<" || args[i] == "|"){
                    i++;
                    continue;
                }
                char_args.push_back(const_cast <char*> (args[i].data()));
            }
            char_args.push_back(NULL);

            execvp(char_args[0], char_args.data());

            cerr << "mysh: " << args[0] << " command not found" << endl;
            exit(127);
        } else {
            if (contains_background) {
                waitpid(pid, NULL, WNOHANG);
            } else {
                waitpid(pid, NULL, 0);
            }
        }

    }

    return 0;
}