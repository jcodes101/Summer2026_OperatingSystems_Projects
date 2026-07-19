[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/ihiuldGr)

commands to run:
~ docker build -t scheduler .
~ docker run -it scheduler
~ docker run shceduler test/<filename>
~ docker run -v ${PWD}/tests:/tests scheduler -j 3 /tests/tasks_priority.txt

1. documentation of (shceduler.cpp)

2a. all of the _#includes_

    -   <sstream> | permits the use of (istringstream) which is used to split strings by any whitespace

    -   <fstream> | provides the use of (ifstream) which is used to read from files

    -   <algorithm> | is used to provide the sort() function to order tasks by priority

2b. the _Task_ struct

    -   this is like the BLUEPRINT for every task. it is the conSTRUCTion that each one must follow so it can all be consistent.

    -   so each task contains...
        +   priority - a number that controls the execution order (lower number = high priority to be executed first/sooner and vice versa)

        +   lineOrder - used to determine whcih line of the file the task came from

        +   args - is the full command that is stored as a dynamic list of strings that can be broken up. ( ex-> echo hi world -> ["echo", "hi", "world"] )

2c. the _parse()_ fucntion

    -   this functions sole responsibility once again is to take an input (or in this case a line of text from a file) and split it into words by whitespace.

2d. using the file

    ```
        if (argc < 2) {
            cerr << "Error - Missing file argument." << endl;
            cerr << "Usage: " << argv[0] << " <filename>" << endl;
            return 1;
        }
    ```

    ^
    -   argc (is the count of command-line arguments) and since argv[0] is the name of the file itself, whenever the error is returned... that means there was no filename given.


    ```
    ifstream file(argv[1]);
        if (!file.is_open()){
            cerr << "Error - Couldn't open file `" << argv[1] << "`" << endl;
            return 1;
        } else {
            cout << "Successfully opened: " << argv[1] << endl;
        }
    ```

    ^
    -   this portion opens the file path that was passed in the first arg and then there are cases for when the file is/isn't able to be read.

2e. parsing loop

    ```
    while (getline(file, line)) {

        lineOrder ++;
        vector<string> splits = parse(line);
        ...
    }
    ```

    ^
    -   the *getline()* function is what reads until there are no more lines to be read (EOF), for each line that is read the lineOrder is incremented by one including blank lines and comments, and the reason being is because this is meant to mirror teh same file line number.

    ```
     if (splits.empty() || splits[0][0] == "#"){
            continue;
        }
    ```

    ^
    -   this portion is for skipping any blank lines and any lines where the first character of the first split is a comment (#) | splits[0][0] - first split, first character

    ```
    if (splits.size() < 2){
            cerr << "Warning - This line has fewer than 2 fields: " << line << endl;
            continue;
    }
    ```

    ^
    -   this is for making sure a warning is shown when a line only has 1 split. A vlaid line always needs a the bare minimum a priority number and a command.

    ```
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
    ```

    ^
    -   the (stoi) is what converts the first split into an integer, and if it is not one an (invalid_argument is caught and throw later). then the command is assigned the first index of the split.

    -   then the rest of the line is the arguments that are passed in afterwards, so it needs to be everything that comes after the command at index [1]. so then they are stored in (args)

    - afterwards the (full_command) is what brings together the command and the arguments. a string array is defined, that passes in the entire command, with the beginning to end of the arguments.

2f. sorting by the _priority_ and _lineOrder_

    ```
    sort(tasks.begin(), tasks.end(), [](const Task &a, const Task &b) {

        if (a.priority == b.priority) {
            return a.lineOrder < b.lineOrder;
        }

        return a.priority < b.priority;
    });
    ```

    ^
    -   this *sort()* function is what orders the elements. and in this case a two-level determincation is used. the main identifier is the (priority) is used to order which commands should be ideally executed first

    -   then the (lineOrder) is used if any two tasks have the same priority number, and in the case that this does happen whichever one appears first is the one that gets executed first.

2g. fork() / execvp() / waitpid()

    -   looping through the tasks... (pid_t pid = fork();) this part is what creates a clone of the process that is called to execute.

    ```
    vector<char*> char_args;
    for (int j = 0; j < tasks[i].args.size(); j++) {
        char_args.push_back(const_cast<char*>(tasks[i].args[j].c_str()));
    }
    char_args.push_back(NULL);
    ```

    ^
    -   after looping through a task, a vector array of characters is defined to store each part of a command.

    -   execvp() is a C function that needs a char*[], and not a vector<string>, so the purpose of this loop is to convert each string into a C-style char and that is done by doing (.c_str()). then when there is nothing else to append to the vector array, null ends it.

    ```
     execvp(char_args[0], char_args.data());
    exit(127);
    ```

    ^
    -   execvp() is what places a new program into the chidl process and if it succeeds the "DONE" status is output, otherwise the error exit code of 127 is shown.

---

## this is the new implementation for checkpoint 2 (project 2 final checkpoint)

2d-2. (new)

    ```
    if (argc >= 4 && string(argv[1]) == "-j") {
        ...
    } else if (argc >= 2) {
        filename = argv[1];
    } else {
        cerr << "Error - Missing file argument." << endl;
        ...
    }
    ```

    ^
    - this is the new argument parsing block. before... the program always assumed argv[1] was the filename. now it has to handle two possible ways i can call it.

    -   the (argc >= 4) check has to come FIRST before even looking at argv[1], argv[2], argv[3] and this is so that because if those indexes dont exist and they are attempted to be read, thats an instant crash.

    so there are three cases now...

        -   if argv[1] is "-j" then argv[2] is the number N and argv[3] is the filename
        -   if there is no "-j" flag then argv[1] is just the filename like before
        -   if nothing was passed at all, it errors out and show how to use


    -   (stoi) is used again here to convert argv[2] into an integer for j_n, same as how it was used for priority. and just like before, if its not a valid number the (invalid_argument) catch handles it.

    -   (j_n) defaults to 1 so if no -j flag is given, behavior is identical to the old checkpoint. this is because the assignment requires -j 1 to match the original output order exactly.

2g. (new)

    ```
    map<pid_t, int> pipeReadings;
    map<pid_t, size_t> pidToTask;
    int running = 0;
    ```

    ^
    -   three new things are defined before the loop even starts.

    -   (pipeReadings) is a map that connects each child's PID to its pipe read-end file descriptor. think of it like a lookup table and "for this PID, here is where i can read what it printed"

    -   (pidToTask) is another map that connects each child's PID to its index in the tasks[] vector. this is needed because waitpid(-1) tells you WHICH child finished but not what task it was running.

    -   (running) is just a counter of how many children are alive right now.

    ```
    while (running >= j_n) {
    pid_t done = waitpid(-1, &status, 0);
    ...
    running--;
    }
    ```

    ^
    -   this inner while loop is what enforces the concurrency limit. before launching a new task, it checks if we are already at the max. if we are, it blocks here and waits for ANY child to finish (thats what the -1 means in waitpid(-1)) before continuing.

    -   once a child finishes, it reads from that childs pipe, logs the output, cleans up both maps, and decrements (running) to open up a slot.

    ```
    int pipefd[2];
    pipe(pipefd);
    // pipefd[0] = read end
    // pipefd[1] = write end
    ```

    ^

    -   a fresh pipe is created for every single task before the fork. the OS gives back two file descriptors and that is one end to write into and one end to read from. data written to [1] comes out of [0].

    ```
    if (pid == 0) {
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        ...
        execvp(char_args[0], char_args.data());
        exit(127);
    }
    ```

    ^

    -   in the child process, (dup2) is what redirects stdout to the pipe write-end. so instead of printing to the terminal, everything the child prints goes into the pipe. then both original pipe fds are closed since dup2 already wired it up.

    -   execvp() replaces the child with the real program. if it succeeds the child is gone and running the task. if it fails, exit(127) signals the error.

    ```
    else {
        close(pipefd[1]);
        pipeReadings[pid] = pipefd[0];
        pidToTask[pid] = i;
        running++;
    }
    ```

    ^

    in the parent, the write-end is closed immediately and the parent only reads, but it never writes. then the read-end and the task index are both stored in their maps keyed by PID, and the running is incremented to reflect the new child.

2h.

    ```
    while (running > 0) {
        pid_t done = waitpid(-1, &status, 0);
        ...
        running--;
    }
    ```

    ^

    -   after the for loop finishes launching all tasks, there may still be children out there that havent finished yet and especially when j_n is greater than 1. the inner while loop in 2g only drains when slots are FULL, so any leftover children need to be cleaned up here.

    -   this loop is basically the same logic as the inner while, just with the condition (running > 0) instead of (running >= j_n). it keeps waiting for any child, reading their pipe output, logging, and cleaning up until every single child has been reaped. this is what prevents zombie processes
