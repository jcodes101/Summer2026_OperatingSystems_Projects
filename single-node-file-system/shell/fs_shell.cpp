// fs_shell.cpp
// PROVIDED FILE - DO NOT MODIFY
//
// Shell client for the file system. Reads a sequence of commands from stdin,
// one per line, and executes them against the file system implemented in
// src/fs.cpp.
//
// Usage:
//   fs_shell <disk_image>
//
// The shell calls fs_mount(<disk_image>) at startup and fs_unmount() at exit.
// Commands (one per line on stdin):
//   format              - fs_format on the disk image (then remounts)
//   mkdir <path>        - fs_mkdir
//   create <path>       - fs_create
//   ls <path>           - fs_ls
//   write <path> <text> - fs_write (writes <text> at offset 0)
//   writeat <path> <offset> <text> - fs_write at a given offset
//   read <path> <size> <offset>    - fs_read, prints bytes read
//   delete <path>       - fs_delete
//   stat <path>         - fs_stat
//
// Each command prints "OK" or "ERR" reflecting the return value, except ls,
// read, and stat which print their own output.

#include "fs.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <sstream>
#include <iostream>

static const char* g_disk = nullptr;

static void report(int rc) {
    if (rc < 0) printf("ERR\n");
    else printf("OK\n");
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <disk_image>\n", argv[0]);
        return 2;
    }
    g_disk = argv[1];

    if (fs_mount(g_disk) != 0) {
        fprintf(stderr, "mount failed for %s\n", g_disk);
        return 1;
    }

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "format") {
            fs_unmount();
            report(fs_format(g_disk));
            fs_mount(g_disk);
        } else if (cmd == "mkdir") {
            std::string path; iss >> path;
            report(fs_mkdir(path.c_str()));
        } else if (cmd == "create") {
            std::string path; iss >> path;
            report(fs_create(path.c_str()));
        } else if (cmd == "ls") {
            std::string path; iss >> path;
            int rc = fs_ls(path.c_str());
            if (rc < 0) printf("ERR\n");
        } else if (cmd == "write") {
            std::string path, text; iss >> path;
            std::getline(iss, text);
            if (!text.empty() && text[0] == ' ') text.erase(0, 1);
            int rc = fs_write(path.c_str(), text.c_str(), text.size(), 0);
            report(rc < 0 ? -1 : 0);
        } else if (cmd == "writeat") {
            std::string path, text; size_t offset;
            iss >> path >> offset;
            std::getline(iss, text);
            if (!text.empty() && text[0] == ' ') text.erase(0, 1);
            int rc = fs_write(path.c_str(), text.c_str(), text.size(), offset);
            report(rc < 0 ? -1 : 0);
        } else if (cmd == "read") {
            std::string path; size_t size, offset;
            iss >> path >> size >> offset;
            char buf[4096];
            if (size > sizeof(buf) - 1) size = sizeof(buf) - 1;
            int rc = fs_read(path.c_str(), buf, size, offset);
            if (rc < 0) { printf("ERR\n"); }
            else { buf[rc] = '\0'; printf("%s\n", buf); }
        } else if (cmd == "delete") {
            std::string path; iss >> path;
            report(fs_delete(path.c_str()));
        } else if (cmd == "stat") {
            std::string path; iss >> path;
            int rc = fs_stat(path.c_str());
            if (rc < 0) printf("ERR\n");
        } else {
            fprintf(stderr, "unknown command: %s\n", cmd.c_str());
        }
    }

    fs_unmount();
    return 0;
}
