// 3a.
#include <iostream>
using namespace std;

#include <string>
#include <vector>
#include <sstream>
#include <thread>
#include <mutex>
#include <queue>
#include <filesystem>
#include <fstream>
#include <condition_variable>
#include <chrono>
#include <set>


// global vars
queue<string> task_queue;
mutex queue_mutex;
mutex io_mutex;
bool done = false;

// global vars, pt.2
condition_variable cv;
int total_words = 0;
int total_files = 0;
vector<int> per_thread_files;
mutex stats_mutex;


// 3b-2., pt.2
void worker(int id, string output_dir) {

    while(true) {
        string filename;

        {
            unique_lock<mutex> lock(queue_mutex);

            cv.wait(lock, [] {
                return !task_queue.empty() || done;
            });

            if (task_queue.empty() && done) {
                return;
            }

            filename = task_queue.front();
            task_queue.pop();
        }

        int word_count = 0;
        string word;
        ifstream file(filename);
        
        if (file.is_open()) {
            while (file >> word) {
                word_count ++;
            }
            file.close();
        }

        string base = filename.substr(filename.find_last_of("/\\") + 1);

        string out_filepath = output_dir + "/" + base + ".result";

        ofstream out(out_filepath);

        if (out.is_open()) {
            out << word_count << endl;
            out.close();
        }

        {
            lock_guard<mutex> stats_lock(stats_mutex);
            total_words += word_count;
            total_files ++;
            per_thread_files[id]++;
        }

        {
            lock_guard<mutex> lock(io_mutex);
            cout << "[thread-" << id << "] " << filename << ": " << word_count << " words" << endl;
        }
    }
}

// 3c.
int main(int argc, char* argv[]) {
    
    int threads = 0;
    int num_files = 0;
    string input_dir;
    string output_dir;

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

    // 3d.
    per_thread_files.resize(threads, 0);

    vector<thread> pool;
    for (int i = 0; i < threads; i++) {
        pool.push_back(thread(worker, i, output_dir));
    }

    namespace fs = filesystem;
    int count = 0;

    set<string> seen_files;

    while (true) {
        try {
            for (auto &entry : fs::directory_iterator(input_dir)) {
                string path = entry.path().string();
                string name = entry.path().filename().string();

                if (name == "done.sentinel") {
                    
                    for (auto &e2 : fs::directory_iterator(input_dir)) {
                        string p = e2.path().string();
                    
                        if (e2.path().extension() == ".txt"
                            && count < num_files
                            && seen_files.find(p) == seen_files.end()) {
                    
                            seen_files.insert(p);
                    
                            {
                                lock_guard<mutex> lock(queue_mutex);
                                task_queue.push(p);
                            }
                    
                            cv.notify_one();
                            count++;
                        }
                    }

                    {
                        lock_guard<mutex> lock(queue_mutex);
                        done = true;
                    }
                    cv.notify_all();
                    goto cleanup;
                }

                if (entry.path().extension() == ".txt" && count < num_files && seen_files.find(path) == seen_files.end()) {
                    seen_files.insert(path);

                    {
                        lock_guard<mutex> lock(queue_mutex);
                        task_queue.push(path);
                    }

                    cv.notify_one();
                    count++;
                }
            }
        }   catch (const fs::filesystem_error &e) {
            cerr << "Error reading the input directory: " << input_dir << endl;
        }
        
        this_thread::sleep_for(chrono::milliseconds(100));
    }

cleanup:
    for (size_t i = 0; i < pool.size(); i++) {
        pool[i].join();
    }

    cout << "=== Summary ===" << endl;
    cout << "Files processed:   " << total_files << endl;
    cout << "Total words:   " << total_words << endl;
    cout << "Per-thread breakdown:" << endl;

    for (int i = 0; i < threads; i++) {
        cout << "  thread-" << i << ": " << per_thread_files[i] << " files" << endl;
    }

    return 0;
}