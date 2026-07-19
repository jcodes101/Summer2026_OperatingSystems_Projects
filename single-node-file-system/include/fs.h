// fs.h
// PROVIDED FILE - DO NOT MODIFY
//
// Interface for the single-node file system. Implement these functions in
// src/fs.cpp. Your on-disk layout, block size, inode design, and free space
// strategy are entirely your own design.

#ifndef FS_H
#define FS_H

#include <cstddef>

#define FS_DISK_SIZE    (1 * 1024 * 1024)   // 1 MB
#define FS_MAX_FILENAME 64                   // max characters in a filename
#define FS_MAX_PATH     256                  // max characters in a full path

// Creates a new disk image at disk_path and initializes an empty file system
// with a root directory. Returns 0 on success, -1 on failure.
int fs_format(const char* disk_path);

// Opens an existing disk image and makes it ready for operations.
// Must be called before any other operation. Returns 0 on success, -1 on failure.
int fs_mount(const char* disk_path);

// Flushes pending state and closes the disk image.
void fs_unmount();

// Creates a directory at path. All parent directories must already exist.
// Returns 0 on success, -1 on failure.
int fs_mkdir(const char* path);

// Prints the contents of the directory at path to stdout, one entry per line.
// Returns 0 on success, -1 if the path does not exist or is not a directory.
int fs_ls(const char* path);

// Creates an empty file at path. Returns 0 on success, -1 on failure.
int fs_create(const char* path);

// Writes size bytes from buf into the file at path starting at offset.
// Extends the file if necessary. Returns bytes written, or -1 on failure.
int fs_write(const char* path, const void* buf, size_t size, size_t offset);

// Reads up to size bytes from the file at path starting at offset into buf.
// Returns bytes read, or -1 on failure.
int fs_read(const char* path, void* buf, size_t size, size_t offset);

// Deletes the file or empty directory at path. Deleting a non-empty directory
// is an error. Returns 0 on success, -1 on failure.
int fs_delete(const char* path);

// Prints metadata for the entry at path to stdout: name, type, size in bytes.
// Returns 0 on success, -1 if the path does not exist.
int fs_stat(const char* path);

#endif // FS_H
