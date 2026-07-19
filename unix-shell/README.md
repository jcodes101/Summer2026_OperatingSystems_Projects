[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/gp6-UO54)

commands to run:
~ docker build -t mysh .
~ docker run -it mysh

1. understanding the "Dockerfile"

- first things first the (Dockerfile) is what tells Docker what is needed and how to build the container to run whatever program is written

a. first things first the (FROM ubuntu:22.04) is what tells the docker container what kind of image to build from and in this case a Ubuntu image, version 22.04 is being used to run this code

b. next is the (WORKDIR /unix-shell), the point of this line is to tell the container what the current working directory is

c. the (RUN apt-get update && apt-get install -y g++ make) is first what updates the tools/dependencies on the package lists that need to be download and then installs that updated list, with the -y flag this is how all prompts are bypassed and then specifically the g++ (c++ compilier) and make is installed in the container

d. next the (COPY . .) line is what copies all files from the current working directory to the destination and in this case is the docker container.

e. the (RUN make) is what actually runs all of the tools from the Makefile to compile the code, as the use of _make_ is to read the Makefile and run the compiler commands

f. and the (CMD ["./mysh"]) is what sets the default commands when the containers runs

==========================================================

2. understanding the "Makefile"

- the Makefile overall is what compiles the shell.cpp to the mysh and makes the executable called _mysh_

a. the (CXX = g++) this is what sets which c++ compiler is being used

b. the (CXXFLAGS = -std=c++17 -Wall) line is what tells the compiler to use c++17, along with the _-Wall_ flag and that is for catching any potential warnings in the code

c. (TARGET = mysh) this is what names the executable

d. the line (SRCS = $(wildcard src/\*.cpp)) searchs for all cpp files that are in the src directory

e. this (.PHONY: all clean) is what sets the _all_ and _clean_ commands as special commands instead of regular file names

f. (all: $(TARGET)) sets the default build target to the executable file

==========================================================

3. documentation of (shell.cpp)

1a. all of the #includes:

    -   <string> | for dealing with commands from the user, file paths, and bound to happen error messages

    -   <vector> | with this we are able to parse however many arguments may be passed in from a command, and it's honestly best as it can grow dynamically

    -   <sstream> | this is key for being able to tokenize, split, and parse text, splitting any line of text into it's own individual using whitespace

    -   <unistd.h> | this is a POSIX system API that ensures different OSs can run the same software, code, etc (and unistd stands for: UNIX standard as well). this is needed for the fork(), execvp(), and other functions that'll be done

    -   <sys/wait.h> | this is for whena child process is still going on and the parent needs to *wait* until the current process is done executing before asking for another command

    -   <csignal> | this is what takes care of systsem signals, so essentially when i press ctrl+c, it would only abort current child that is running a process instead of crashing

    -   <cstring> | bridges a gap between c++ and c system needs for certain string functions

    -   <cerrno> | this is used to print exactly why a certain function may have failed, without this just numbers like -1 would be printed

    -   <limits.h> | this include contains the max and min "limits" that certain intergers data types can hold, and it also uses certain pre-defined variable names

    -   <fcntl.h> | provides functions that i need for controlling the fd (file descriptors) like... O_CREAT, O_TRUC, O_WRONLY

1b. the (parse) function is one of the main core parts of this entire program, because it is needed to split, or in other words tokenize the commands/input. essentially this function is what splits each part of the command by whitespace and stores it in a dynamic vector array.

1c. this fuction checks if there is any input, and if not just goes to the next line

1d. - a args vector of strings is set to parse function that breaks up a command into it's individual pieces separated by whitespace

      -   if there are no args, continue on

      -   if the user types "exit" then the shell is exited

1e. this is to implement the fuction of the "pwd" which is meant to output the current directory or folder that you are in

1f. this is for changing the directory or folder that you are in, and it has checks if 1. there are not enough arguments in the command (meaning if _cd_ was the only thing input or if you enter the cd and the folder you wanted to switch to in the same command -> ex \*cdfolder2) and 2. if the folder you are looking to switch to simply isn't there

1g. / 1h. so a tiny bit of background...

- without the libraries like <unistd.h> that gives up fork() and execvp() and the <sys/wait.h> that provides waitpid() this shell would not know how to do commands like ls or mkdir and whatnot

now the realL: ====>

- pid_t (process id type) is a certain int that the os uses to keep trakc of a certain programs unique id. basically how it keeps track of all kinds of processes that are running and tracks them.

- fork() is used to clone the shell process and have two exact copies running in memory at the same time. so the _parent_ would have a pid of 5272 for example, and the _child_ is always 0. if it is 0 that means the clone process worked.

- and this line (signal(SIGINT, SIG_DFL);) is similar to (signal(SIGINT, SIG_IGN);), however the purpose of it this time is because the child is running you dont want to cancel out the parent so instead everything is set back to default.

- the purpose of the for loop is to convert the c++ style string into c-style since these types of commands are c-style based. this is essentially so these can communicate with one another and it transitions fine.

- and then the execvp() will take whatever was written and will search the library in the PATH, like the environment variables to find the executable matching what command / string was input

- then the (else) block is for the parent waiting for the child to finish whatever process it was doing and when a for a new command to take place

1i. iterate through the vector array and check if the ">" is found and if it is, that is when the operation of what it is meant to do

- first it is checked to see if there is an "out of bounds", so in the event if ">" is the last element in the index (or token) in other words -> ex. echo "hi there" >

- then we use fd (file descriptor) to open the last element in the array so in this example... echo "hello" > greeting.txt, it would open greeting.txt for writing if it exits already otherwise if it didn't it would create one on the spot

- if fd ever is equal to a negative (which it is never able to, only supposed to be 0, 1, or 2) and error is returned

- then an if block with the _dup2()_ function is used to check if... but first the dup2() function is executed to basically copy the content of the fd to a new file and in the event it is eqal to -1 then an error is output and the _close(fd)_ since it isn't needed anymore

- lastly the addition in the...

'''
vector<char\*> char_args;
for (size_t i = 0; i < args.size(); i++) {...}
'''

a check is needed to check if i is ever equal to ">" so it is never skipped and then the rest of the array is continued to be built to execute the function

1i-2. the ">>" is essentially the exact same function as the ">", but instead the O_TRUNC changes to O_APPEND to match the ">>" with the correct function it is supposed to produce

1i-3. for "<" is the same but instead of doing (O_WRONLY | O_CREAT | O_APPEND) or (O_WRONLY | O_CREAT | O_TRUC) the only needed thing is (O_RDONLY)

1j. okay... first and foremost we need to check for a pipe BEFORE the parent fork because a pipe is essentially TWO children being forked

'''
bool contains_pipe = false;
size_t pipeIdx = 0;

        for (size_t i = 0; i < args.size(); i++) {
            if (args[i] == "|") {
                contains_pipe = true;
                pipeIdx = i;
                break;
            }
        }

'''

^ this portion basically a preset checks for a pipe in the command and saves it's index

- then we enter a boolean if, that is IF the command actually does have a pipe and then we make a _fd_pipe[2]_ to have to placeholder for both sides of the command

'''
vector<string> left(args.begin(), args.begin() + pipeIdx);
vector<string> right(args.begin() + pipeIdx + 1, args.end());
'''

^ the left is everything before the pipe and the right is everything after the pipe, and for the (right) side the "+1" is so it skips the pipe itself so it doesn't go in either command, the whole point is just checking for the pipe

'''
if (pipe(fd_pipe) == -1) {
perror("mysh: pipe error | missing commands");
continue;
}
'''

^ this is the part that actually calls the OS and creates the pipe and places file descriptors in both _fd_pipe[0]_ and _fd_pipe[1]_

'''
pid_t pid1 = fork();
if (pid1 == 0){...}
'''

^ this forks the FIRST child and the rest of the logic...

'''
dup2(fd_pipe[1], STDOUT_FILENO);
'''

^ places standard output in file descriptor 1 and points it to _fd_pipe[1]_, which writes to the end of the pipe

then both of them closed because nothing needs to be read from either of them while inside of the left _if_ statement

'''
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

'''

^ this logic essentially still builds the char\* array, but instead it skips over all of the other signs

- then everything is repeated about the same for the _right_

1k. similar to the pipe it is a pre-check if the "&" is present in the command input and the index is marked as well. after that we do a _if_ statement checking if the boolean for the ampersand is true and then afterwards it is erased, and the reason being is because it used to detect what should be the functionality if it is detected and not a part of the actual command that should be built into the char_args array

1k-2.
this (signal(SIGCHLD, SIG_IGN);) is for when the background child process is done, and it becomes a zombie, it's done but is still taking up a place, and this is basically for cleaning it up
