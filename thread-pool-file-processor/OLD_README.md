[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/TgvpNpey)

commands to run:

    +   docker build -t processor .

    +   docker run -v ${PWD}/tests:/test processor -t 2 -n 3 /test/input /test/output

    +   docker run -v ${PWD}/tests:/data processor ./processor -t 4 -n 10 /data/input /data/output

        -   New-Item (or 'touch') tests/input/done.sentinel (this checks it)

    + docker compose build

    + docker compose up | docker compose up --build

    + docker compose down

    + docker compose down -v

1. documentation of (processor.cpp)

3a. all of the _#includes_

    - <thread> | helps to create and manage threads, with this concurrent workers are able to be made

    - <mutex> | gives locks to prevent multiple threads attempting to grab the same file which could corrupt data and the queue

    - <queue> | allows a storing/waiting of tasks to be queued and wait for execution

    - <filesystem> | provides file directory operations to use

    - <fstream> | allows the use of (ifstream) so the worker thread can read a file, and (ofstream) so the worker can write results

    - <condition_variable> | allows a thread to sleep and be inactive until there is another thread that says there is a task that has to be done, it saves CPU time, so instead of constantly polling and checking, it goes inactive until there is a task that has entered the queue or until a program is done running

    - <chrono> | used to pause the thread for a 100 milliseconds, and provides time durations used to check for new files

gloab vars:

    // pt.1
        -   queue<string> task_queue;
            ^ this is the lists of tasks in the queue

        -   mutex queue_mutex;
            ^ this protects the queue from getting corrupt

        -   mutex io_mutex;
            ^ protects the console output, used so several worker threads dont print at the same time

        -   bool done;
            ^ this is a flag that lets the worker threads know whether the program has finished adding new work

    // pt.2
        -   condition_variable;
            ^ this is a condition varibale used to tell the worker threads there is work that is in the queue

        -   int total_words;
            ^ that total amount of all words that have been processed through

        -   int total_files;
            ^ this counts how many files have been processed

        -   vector<int> per_thread_files;
            ^ this stores how many files each individual worker thread processed

        -   mutex stats_mutex;
            ^ protects the stat vars, this is so two threads don't update the totals at the same time and even end up losing data

3b. the parse function...

    ```
    vector<string> parse(const string &line){

        vector<string> splits;
        istringstream stream(line);
        string split;

        while (stream >> split){
            splits.push_back(split);
        }

        return splits;
    }
    ```

    ^
    -   this function is used to split each part of the command/input into its own token/split, splitting it by whitespace, piece by piece

3b-2.: worker function

    -   this function loops until there are no more tasks to do

    -   it locks the queue to then check if anything is waiting to get executed, otherwise it is unlocked until any tasks are found to be done

    -   afterwards the next filename is grabbed and removed from the queue and then the queue is unlocked and the (ifstream) opens the file to read it word by word.

    - lastly the word count is written to the result file in the output directory and then the output is locked so no two or more files can write to the same one, prints the log and then is unlocked afterwards and that is what lock_guard does.

    mutex fact:
        -   queue_mutex is what makes sure only one thread gets one filename at a time
        -   io_mutex protects the stdout, this is because the cout is also shared, which is something that two threads can print to

3b-2., pt.2: updated worker function

    -   the overall purpose of this function is to be executed by every thread in the thread pool. each worker waits for a file to become available, then its processed, writes back the results, after that it updates the shared stats, and then it continues until the program signals when everything is all done and over

    -   the 'while(true)' infinite loop has each worker continue running until it is stopped

    `
         string filename;

        {
            unique_lock<mutex> lock(queue_mutex);

            // this sleeps until there is work or until everything's done and over with
            cv.wait(lock, [] {
                return !task_queue.empty() || done;
            });
        ...
        }
    `
    ^   this portion is waiting for work, the 'unique_lock' is used to be able to be temporarily unlocked and then re-locked. then the 'cv.wait() is used to tell the worker to stay inactive until there is a file in teh queue, or until files are done being added.

    `
        if (task_queue.empty() && done) {
            return;
        }
    `
    ^   this is when the files are done being added and there are no files left in the queue to do, and then the worker has nothing left to do, it exits the thread.

    `
        filename = task_queue.front();
        task_queue.pop();
    `
    ^   then the worker removes the filename from the queue

    `
        int word_count = 0;
        string word;
        ifstream file(filename);
    `
    ^   this part is where the text file is opened

        then...

            `
            if (file.is_open()) {
                while (file >> word) {
                    word_count ++;
                }
                file.close();
            }
            `
            ^   this reads one word at a time until the EOF has been reached

    `
        string base = filename.substr(filename.find_last_of("/\\") + 1);
    `
    ^   this creates the output file so only the name of the txt file is extracted
        ex. filename could be... input/sample.txt ->
            -> or... C:\input\sample.txt
            -> then the only part extracted is -> sample.txt

    `
        string out_filepath =
        output_dir + "/" + base + ".result";
    `
    ^   this creates the ouput file
        ex. output/sample.txt.result

    `
        ofstream out(out_filepath);

        if (out.is_open()) {
            out << word_count << endl;
            out.close();
        }
    `
    ^ this counts the amount words that the output file had

    `
        {
            lock_guard<mutex> stats_lock(stats_mutex);
            total_words += word_count;  <- adds a files word count to the running total
            total_files ++;             <- counts a completed file
            per_thread_files[id]++;     <- records that specific thread processed another file
        }
    `
    ^   this is so that workers can't update simutaneously, and so that there would be no incorrect totals

    `
        {
            lock_guard<mutex> lock(io_mutex);
            cout << "[thread-" << id << "] " << filename << ": " << word_count << " words" << endl;
        }
    `
    ^ this prevents multiple threads from writing to the (cout) at the same time messing up the output logs

3c. the main / overall project

    -   int threads = 0; <- this is the number of threads there are

    -   int num_files = 0; <- this is the number of files there are

    -   string input_dir;<- this is the input directory where the input commands are

    -   string output_dir; <- this is the output directory where the results go


    ```
        if (argc >= 7 && string(argv[1]) == "-t" && string(argv[3]) == "-n") {
            try {
                threads = stoi(argv[2]);
                num_files = stoi(argv[4]);
            } catch (const invalid_argument &e) {
                cerr << "Error: There are invalid values for -t or -n, or both. " << endl;
                return 1;
            }

            input_dir = argv[5];
            output_dir = argv[6];

        } else {
            cerr << "Error - Invalid arguments." << endl;
            cerr << "Usage: " << argv[0] << " -t <threads> -n <num_files> <input_dir> <output_dir>" << endl;
            return 1;
        }
    ```
    ^
    -   the purpose of this portion is to check if certain indexes, specifically 1 and 3 for the flags -t (the number of threads 'int threads') and -n (the number of files 'int num_files').

    -   afterwards it converts the index right after them into numbers as they are meant to be integers, otherwise an error is output.

    -   then in the last two indexes, the input and output directories are placed, then if anything else the correct usage is shown if an error arises.

    ```
        try{
        int count = 0;
        namespace fs = filesystem;
        for (auto &entry : fs::directory_iterator(input_dir)) {

            if (count >= num_files) break;

            fs::path extension = entry.path().extension();

            if (extension == ".txt") {
                task_queue.push(entry.path().string());
                count++;
            }
        }

        } catch (const fs::filesystem_error &e) {
            cerr << "Error: Couldn't open input directory: " << input_dir << endl;
            return 1;
        }
    ```
    ^
    -   this portion interates through the directory, getting the extension using the 'entry.path().extension()' method(s) and checking if only .txt files are given

    -   then afterwards the path to that file/tasks is pushed into the task queue, and errors are handled last if anything comes up as well.

3d. updated main / thread pool

    ```
        per_thread_files.resize(threads, 0);
    ```

    ^

    - this initializes the vector that stores how many files each worker thread processed

    - the vector is resized based on however many threads were given through the command line

    - ex. if there are 4 threads, then the vector would look something like...

    ```
    [0] [0] [0] [0]
    ```

    where each index belongs to one worker thread

    ```
        vector<thread> pool;

        for (int i = 0; i < threads; i++) {
            pool.push_back(thread(worker, i, output_dir));
        }
    ```

    ^

    - this creates the thread pool

    - afterwards each worker thread is started and stored inside of the vector

    - each thread immediately begins executing the worker() function and waits for work to appear in the queue

    - the (id) being passed is used so each worker knows which thread it is

    ```
        namespace fs = filesystem;
        int count = 0;
    ```

    ^

    - this creates a shorter alias for the filesystem library so i dont have to keep typing filesystem::

    - count is used to keep track of how many files have already been added into the task queue

    ```
        while (true) {...}
    ```

    ^

    - this is an infinite loop that continuously watches the input directory for any new files

    - instead of only checking the directory once, it keeps checking until it finds the (done.sentinel) file

    ```
        for (auto &entry : fs::directory_iterator(input_dir)) {...}
    ```

    ^

    - this iterates through every file inside of the input directory

    - each file is represented by (entry)

    ```
        string path = entry.path().string();
        string name = entry.path().filename().string();
    ```

    ^

    - path stores the full path to the file

    ex.

    ```
    input/sample.txt
    ```

    - name only stores the filename itself

    ex.

    ```
    sample.txt
    ```

    ```
        if (name == "done.sentinel") {...}
    ```

    ^

    - this checks whether the special file named (done.sentinel) exists

    - this file tells the processor that no more text files are going to be generated

    - after this point the workers should finish whatever work is left and then stop

    ```
        for (auto &e2 : fs::directory_iterator(input_dir)) {
            if (e2.path().extension() == ".txt" && count < num_files) {
                lock_guard<mutex> lock(queue_mutex);
                task_queue.push(e2.path().string());
                cv.notify_one();
                count++;
            }
        }
    ```

    ^

    - before shutting down, one last pass through the directory is made

    - if there are still any (.txt) files left that have not been added yet, they are pushed into the task queue

    - afterwards one sleeping worker thread is notified that another task is waiting

    ```
        {
            lock_guard<mutex> lock(queue_mutex);
            done = true;
        }

        cv.notify_all();
    ```

    ^

    - once all of the remaining files have been added, the done flag is changed to true

    - afterwards every worker thread is woken up using (notify_all())

    - this lets each worker check if the queue is empty, and if there is no more work left then the worker exits

    ```
        goto cleanup;
    ```

    ^

    - after the program knows there are no more files being generated, it jumps to the cleanup section

    - this avoids staying inside of the infinite loop forever

    ```
        if (entry.path().extension() == ".txt" && count < num_files) {
            lock_guard<mutex> lock(queue_mutex);
            task_queue.push(path);
            cv.notify_one();
            count++;
        }
    ```

    ^

    - if the file currently being looked at is a (.txt) file, then it is added into the task queue

    - only files ending in (.txt) are processed

    - after adding the task, one worker thread is notified that work is available

    ```
        this_thread::sleep_for(chrono::milliseconds(100));
    ```

    ^

    - after each scan of the directory, the program sleeps for 100 milliseconds

    - this prevents the CPU from constantly checking the directory thousands or even millions of times every second

    - after the 100 milliseconds are over, it checks the directory again

    cleanup:

    ```
        for (size_t i = 0; i < pool.size(); i++) {
            pool[i].join();
        }
    ```

    ^

    - this waits for every worker thread to completely finish before the program exits

    - join() makes sure that all workers are done processing files before continuing

    ```
        cout << "=== Summary ===" << endl;
        cout << "Files processed: " << total_files << endl;
        cout << "Total words: " << total_words << endl;
    ```

    ^

    - after every worker has finished, a summary is printed

    - this displays the total amount of files that were processed along with the total number of words counted

    ```
        for (int i = 0; i < threads; i++) {
            cout << "thread-" << i << ": "
                << per_thread_files[i] << " files" << endl;
        }
    ```

    ^

    - lastly, each worker thread's statistics are displayed

    - this shows exactly how many files each worker thread processed before the program finished

3e. docker-compose.yml

    `
    services:
    `
    ^
    -   this begins defining all of the containers/services that are going to be started together

    -   in this project there are two services, the generator and the processor

    ---

    `
    generator:
    `
    ^
    -   this is the generator container

    -   its job is to continuously create text files inside of the shared input directory


    `
    build:
        context: ./generator
    `

    ^
    -   this tells docker to build the generator image using the Dockerfile that is inside of the generator folder

    `
    volumes:
        - shared-data:/data/input
    `

    ^
    -   this creates/mounts the shared docker volume

    -   the generator writes all of its generated (.txt) files into (/data/input)

    `
    processor:
    `

    ^
    -   this is my processor container

    -   this is the program that watches the shared input directory and processes every (.txt) file that appears

    `
    build:
        context: .
    `

    ^
    -   this builds my processor using the Dockerfile that is located in the project root directory

    `
    volumes:
        - shared-data:/data/input
        - ./tests/output:/data/output
    `

    ^
    -   the first volume mounts the exact same shared input directory that the generator is writing to

    -   because both containers are using the same named volume, the processor can immediately see every new file that the generator creates

    -   the second volume maps my local tests/output folder to (/data/output) inside of the container

    -   afterwards every (.result) file gets written back into my local tests/output directory

    `
    command:
        - "./processor"
        - "-t"
        - "4"
        - "-n"
        - "10"
        - "/data/input"
        - "/data/output"
    `

    ^
    -   this is the command that docker executes when the processor container starts

    -   this runs my processor with 4 worker threads

    -   it processes up to 10 files

    -   it reads the input files from (/data/input)

    -   it writes every (.result) file into (/data/output)

    `
    depends_on:
        - generator
    `

    ^
    -   this tells docker that the generator container should start before the processor

    -   this helps ensure that the generator service is available when the processor begins watching the shared directory

    `
    volumes:
        shared-data:
    `

    ^
    -   this creates the named docker volume called (shared-data)

    -   this volume is shared between both containers

    -   because both services mount the exact same volume, they are able to communicate through the filesystem

    -   the generator writes new text files into the shared volume and then the processor reads those same files from the same shared volume
