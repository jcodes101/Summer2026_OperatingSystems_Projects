// 2a.
#include <iostream>
using namespace std;

#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <unistd.h>
#include <sys/wait.h>

#include <map>

// 2b.
struct Task {
    int priority;
    int lineOrder;
    vector<string> args;
};

// 2c.
vector<string> parse(const string &line){
    
    vector<string> splits;
    istringstream stream(line);
    string split;

    while (stream >> split){
        splits.push_back(split);
    }

    return splits;
}

// 2d.
int main(int argc, char* argv[]) {

    // new 2d-2.
    int j_n = 1;
    string filename;

    if (argc >= 4 && string(argv[1]) == "-j") {
        try {
            j_n = stoi(argv[2]);
        } catch (const invalid_argument &e) {
            cerr << "Error: There Is An Invalid Value for -j: " << argv[2] << endl;
            return 1;
        }

        filename = argv[3];
    
    } else if (argc >= 2) {
        filename = argv[1];

    } else {
        cerr << "Error - Missing file argument." << endl;
        cerr << "Usage: " << argv[0] << " [-j N] <filename> " << endl;
        return 1;
    }

    ifstream file(filename);
    if (!file.is_open()){
        cerr << "Error - Couldn't open file `" << filename << "`" << endl;
        return 1;
    } else {
        cout << "Successfully opened: " << filename << endl;
    }
    // end 2d-2. new

    // old
    // if (argc < 2) {
    //     cerr << "Error - Missing file argument." << endl;
    //     cerr << "Usage: " << argv[0] << " <filename> " << endl;
    //     return 1;
    // }

    // ifstream file(argv[1]);
    // if (!file.is_open()){
    //     cerr << "Error - Couldn't open file `" << argv[1] << "`" << endl;
    //     return 1;
    // } else {
    //     cout << "Successfully opened: " << argv[1] << endl;
    // }
    // end old
    
    vector <Task> tasks;
    string line;
    string split;
    int lineOrder = 0;
    
    // 2e.
    while (getline(file, line)) {

        lineOrder ++;
        vector<string> splits = parse(line);

        if (splits.empty() || splits[0][0] == '#'){
            continue;
        }
        
        if (splits.size() < 2){
            cerr << "Warning - This line has fewer than 2 fields: " << line << endl;
            continue;
        } 
        
        try{
            int priority = stoi(splits[0]);
            string command = splits[1];
            vector<string> args(splits.begin() + 2, splits.end());
            
            vector<string> full_command = {command};
            full_command.insert(full_command.end(), args.begin(), args.end());

            Task t;
            t.priority = priority;
            t.lineOrder = lineOrder;
            t.args = full_command;
            
            tasks.push_back(t);
        
        } catch (const invalid_argument &e) {
            cerr << "Warning - Invalid Priority, May Not Be A Number. Skipped... : "<< splits[0] << endl;
        }
    }

    // 2f.
    sort(tasks.begin(), tasks.end(), [](const Task &a, const Task &b) {

        if (a.priority == b.priority) {
            return a.lineOrder < b.lineOrder;
        }

        return a.priority < b.priority;
    });
    
    // old 2g.
    // for (size_t i = 0; i < tasks.size(); i++) {

    //     pid_t pid = fork();

    //     if (pid < 0) {
    //         cerr << "Fork Failed." << endl;
    //         continue;
    //     }

    //     if (pid == 0) {

    //         vector<char*> char_args;
    //         for (size_t j = 0; j < tasks[i].args.size(); j++) {
    //             char_args.push_back(const_cast<char*>(tasks[i].args[j].c_str()));
    //         }
    //         char_args.push_back(NULL);

    //         execvp(char_args[0], char_args.data());
    //         exit(127);

    //     } else {
    //         int status;
    //         waitpid(pid, &status, 0);
    //         cout << "[DONE] " << pid << " | priority: " << tasks[i].priority << " | task: " << tasks[i].args[0] << " | exit: " << WEXITSTATUS(status) << endl;
    //     }
    // }
    // end old 2g.

    // new 2g.
    map<pid_t, int> pipeReadings;
    map<pid_t, size_t> pidToTask;
    int running = 0;

    for (size_t i = 0; i < tasks.size(); i++) {

        while (running >= j_n) {
            int status;
            pid_t done = waitpid(-1, &status, 0);

            string output = "(none)";
            if (pipeReadings.count(done)) {
                char buf[81];
                int fd = pipeReadings[done];
                ssize_t n = read(fd, buf, 80);
                if (n > 0) {
                    buf[n] = '\0';
                    if (buf[n-1] == '\n') buf[n-1] = '\0';
                    output = string(buf);
                }
                close(fd);
                pipeReadings.erase(done);
            }

            size_t idx = pidToTask[done];
            cout << "[DONE] " << done << " | priority: " << tasks[idx].priority << " | task: " << tasks[idx].args[0] << " | exit: " << WEXITSTATUS(status) << " | output: " << output << endl;
            pidToTask.erase(done);
            running--;
        }

        int pipefd[2];
        if (pipe(pipefd) < 0) {
            cerr << "Pipe Failed." << endl;
            continue;
        }

        pid_t pid = fork();

        if (pid < 0) {
            cerr << "Fork Failed." << endl;
            close(pipefd[0]);
            close(pipefd[1]);
            continue;
        }

        if (pid == 0) {
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[0]);
            close(pipefd[1]);

            vector<char*> char_args;
            for (size_t j = 0; j < tasks[i].args.size(); j++) {
                char_args.push_back(const_cast<char*>(tasks[i].args[j].c_str()));
            }
            char_args.push_back(NULL);

            execvp(char_args[0], char_args.data());
            exit(127);

        } else {
            close(pipefd[1]);
            pipeReadings[pid] = pipefd[0];
            pidToTask[pid] = i;
            running++;
        }
    }

    // 2h.
    while (running > 0) {
        int status;
        pid_t done = waitpid(-1, &status, 0);

        string output = "(none)";
        if (pipeReadings.count(done)) {
            char buf[81];
            int fd = pipeReadings[done];
            ssize_t n = read(fd, buf, 80);
            if (n > 0) {
                buf[n] = '\0';
                if (buf[n-1] == '\n') buf[n-1] = '\0';
                output = string(buf);
            }
            close(fd);
            pipeReadings.erase(done);
        }

        size_t idx = pidToTask[done];
        cout << "[DONE] " << done << " | priority: " << tasks[idx].priority << " | task: " << tasks[idx].args[0] << " | exit: " << WEXITSTATUS(status) << " | output: " << output << endl;
        pidToTask.erase(done);
        running--;
    }

    return 0;
}
