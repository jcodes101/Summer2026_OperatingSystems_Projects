// 5a.
#include "fs.h"
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>

using namespace std;

// 5b.
#define BLOCK_SIZE 512
#define INODE_COUNT 128
#define TOTAL_BLOCKS (FS_DISK_SIZE / BLOCK_SIZE)

#define SUPERBLOCK_OFFSET 0
#define INODE_TABLE_OFFSET BLOCK_SIZE
#define BITMAP_OFFSET (INODE_TABLE_OFFSET + INODE_COUNT * sizeof(Inode))
#define DATA_OFFSET (BITMAP_OFFSET + TOTAL_BLOCKS / 8)

// 5c.
struct Superblock {
    uint32_t magic;
    uint32_t block_size;
    uint32_t total_blocks;
    uint32_t inode_count;
};
#define FS_MAGIC 0xDEADBEEF

// 5d.
struct Inode {
    bool is_used;
    bool is_dir;
    char name[FS_MAX_FILENAME];
    uint32_t size;
    int32_t parent;
    uint32_t blocks[8];
};

// 5e. in-memory state
static FILE* disk = nullptr;
static Superblock superblock;
static Inode inodes[INODE_COUNT];
static uint8_t bitmap[TOTAL_BLOCKS / 8];

// 5f. 
void flush_inodes() {
    fseek(disk, INODE_TABLE_OFFSET, SEEK_SET);
    fwrite(inodes, sizeof(Inode), INODE_COUNT, disk);

    fflush(disk);
}

void flush_bitmap() {
    fseek(disk, BITMAP_OFFSET, SEEK_SET);
    fwrite(bitmap, 1, TOTAL_BLOCKS / 8, disk);

    fflush(disk);
}

int alloc_inode() {
    for (int i = 0; i < INODE_COUNT; i++) {
        if (!inodes[i].is_used) return i;
    }
    return -1;
}

int alloc_block() {
    for (int i = 0; i < TOTAL_BLOCKS; i++) {
        int byte = i / 8;
        int bit  = i % 8;
        if (!(bitmap[byte] & (1 << bit))) {
            bitmap[byte] |= (1 << bit);
            flush_bitmap();
            return i;
        }
    }
    return -1;
}

int resolve_path(const char* path) {
    if (strcmp(path, "/") == 0) return 0;

    char buf[FS_MAX_PATH];
    strncpy(buf, path, FS_MAX_PATH);

    int current = 0;
    char* token = strtok(buf, "/");

    while (token != nullptr) {
        bool found = false;
        for (int i = 1; i < INODE_COUNT; i++) {
            if (inodes[i].is_used &&
                (int)inodes[i].parent == current &&
                strcmp(inodes[i].name, token) == 0) {
                current = i;
                found = true;
                break;
            }
        }
        if (!found) return -1;
        token = strtok(nullptr, "/");
    }
    return current;
}

void split_path(const char* path, char* parent_out, char* name_out) {
    strncpy(parent_out, path, FS_MAX_PATH);
    const char* slash = strrchr(path, '/');
    if (slash == path) {
        strcpy(parent_out, "/");
    } else {
        strncpy(parent_out, path, slash - path);
        parent_out[slash - path] = '\0';
    }
    strncpy(name_out, slash + 1, FS_MAX_FILENAME);
}

// 5g.
int fs_format(const char* disk_path) {

    FILE* f = fopen(disk_path, "wb");
    if (!f) return -1;

    uint8_t zero[BLOCK_SIZE] = {0};
    for (int i = 0; i < TOTAL_BLOCKS; i++) {
        fwrite(zero, 1, BLOCK_SIZE, f);
    }

    Superblock sb;
    sb.magic = FS_MAGIC;
    sb.block_size = BLOCK_SIZE;
    sb.total_blocks = TOTAL_BLOCKS;
    sb.inode_count = INODE_COUNT;

    fseek(f, SUPERBLOCK_OFFSET, SEEK_SET);
    fwrite(&sb, sizeof(Superblock), 1, f);

    Inode blank_inodes[INODE_COUNT];
    memset(blank_inodes, 0, sizeof(blank_inodes));

    blank_inodes[0].is_used = true;
    blank_inodes[0].is_dir = true;
    blank_inodes[0].parent = -1;
    blank_inodes[0].size = 0;

    strncpy(blank_inodes[0].name, "/", FS_MAX_FILENAME);

    fseek(f, INODE_TABLE_OFFSET, SEEK_SET);
    fwrite(blank_inodes, sizeof(Inode), INODE_COUNT, f);

    fflush(f);
    fclose(f);
    return 0;
}

// 5h.
int fs_mount(const char* disk_path) {

    disk = fopen(disk_path, "r+b");
    if (!disk) {
        return 0;
    }

    fseek(disk, SUPERBLOCK_OFFSET, SEEK_SET);
    fread(&superblock, sizeof(Superblock), 1, disk);

    if (superblock.magic != FS_MAGIC) {
        fclose(disk);
        disk = nullptr;
        return -1;
    }

    fseek(disk, INODE_TABLE_OFFSET, SEEK_SET);
    fread(inodes, sizeof(Inode), INODE_COUNT, disk);

    fseek(disk, BITMAP_OFFSET, SEEK_SET);
    fread(bitmap, 1, TOTAL_BLOCKS / 8, disk);

    return 0;
}

// 5i.
void fs_unmount() {
    if (!disk) return;
    flush_inodes();
    flush_bitmap();
    fclose(disk);
    disk = nullptr;
}

// 5j.
int fs_mkdir(const char* path) {

    char parent_path[FS_MAX_PATH];
    char name[FS_MAX_FILENAME];
    split_path(path, parent_path, name);

    int parent_idx = resolve_path(parent_path);
    if (parent_idx < 0) return -1;
    if (!inodes[parent_idx].is_dir) return -1;

    int idx = alloc_inode();
    if (idx < 0) return -1;

    inodes[idx].is_used = true;
    inodes[idx].is_dir = true;

    inodes[idx].parent = parent_idx;
    inodes[idx].size = 0;

    memset(inodes[idx].blocks, 0, sizeof(inodes[idx].blocks));
    strncpy(inodes[idx].name, name, FS_MAX_FILENAME);

    flush_inodes();
    return 0;

}

// 5k.
int fs_ls(const char* path) {

    int idx = resolve_path(path);
    if (idx < 0) return -1;
    if (!inodes[idx].is_dir) return -1;

    for (int i = 0; i < INODE_COUNT; i++) {
        if (inodes[i].is_used && (int)inodes[i].parent == idx) {
            printf("%s\n", inodes[i].name);
        }
    }
    return 0;

}

// 5l.
int fs_create(const char* path) {

    char parent_path[FS_MAX_PATH];
    char name[FS_MAX_FILENAME];
    
    split_path(path, parent_path, name);

    int parent_idx = resolve_path(parent_path);

    if (parent_idx < 0) return -1;
    if (!inodes[parent_idx].is_dir) return -1;

    int idx = alloc_inode();
    if (idx < 0) return -1;

    inodes[idx].is_used = true;
    inodes[idx].is_dir = false;

    inodes[idx].parent = parent_idx;
    inodes[idx].size = 0;

    memset(inodes[idx].blocks, 0, sizeof(inodes[idx].blocks));
    strncpy(inodes[idx].name, name, FS_MAX_FILENAME);

    flush_inodes();
    return 0;
}

// 5m.
int fs_write(const char* path, const void* buf, size_t size, size_t offset) {

    int idx = resolve_path(path);

    if (idx < 0) return -1;
    if (inodes[idx].is_dir) return -1;

    size_t bytes_written = 0;

    while (bytes_written < size) {

        size_t current_offset = offset + bytes_written;

        int block_idx = current_offset / BLOCK_SIZE;
        int block_offset = current_offset % BLOCK_SIZE;

        if (block_idx >= 8) return -1;

        if (inodes[idx].blocks[block_idx] == 0) {
            int new_block = alloc_block();
            if (new_block < 0) return -1;
            inodes[idx].blocks[block_idx] = new_block;
        }

        size_t can_write = BLOCK_SIZE - block_offset;
        size_t to_write = (size - bytes_written < can_write) ? size - bytes_written : can_write;

        long disk_pos = DATA_OFFSET + inodes[idx].blocks[block_idx] * BLOCK_SIZE + block_offset;

        fseek(disk, disk_pos, SEEK_SET);
        fwrite((const char*)buf + bytes_written, 1, to_write, disk);
        fflush(disk);

        bytes_written += to_write;
    }

    if (offset + bytes_written > inodes[idx].size) {
        inodes[idx].size = offset + bytes_written;
    }

    flush_inodes();
    return bytes_written;
}

// 5n.
int fs_read(const char* path, void* buf, size_t size, size_t offset) { 
    
    int idx = resolve_path(path);

    if (idx < 0) return -1;
    if (inodes[idx].is_dir) return -1;

    if (offset >= inodes[idx].size) return 0;
    size_t to_read_total = inodes[idx].size - offset;
    if (to_read_total > size) to_read_total = size;

    size_t bytes_read = 0;

    while (bytes_read < to_read_total) {

        size_t current_offset = offset + bytes_read;
        int block_idx = current_offset / BLOCK_SIZE;
        int block_offset = current_offset % BLOCK_SIZE;

        if (block_idx >= 8) break;
        if (inodes[idx].blocks[block_idx] == 0) break;

        size_t can_read = BLOCK_SIZE - block_offset;
        size_t to_read = (to_read_total - bytes_read < can_read) ? to_read_total - bytes_read : can_read;

        long disk_pos = DATA_OFFSET + inodes[idx].blocks[block_idx] * BLOCK_SIZE + block_offset;

        fseek(disk, disk_pos, SEEK_SET);
        fread((char*)buf + bytes_read, 1, to_read, disk);

        bytes_read += to_read;
    }

    return bytes_read;

}

// 5o.
int fs_delete(const char* path) { 
    
    int idx = resolve_path(path);

    if (idx < 0) return -1;
    if (idx == 0) return -1;

    if (inodes[idx].is_dir) {
        for (int i = 0; i < INODE_COUNT; i++) {

            if (inodes[i].is_used && (int)inodes[i].parent == idx) {
                return -1;
            }
        }
    }

    for (int i = 0; i < 8; i++) {

        if (inodes[idx].blocks[i] != 0) {
            int b = inodes[idx].blocks[i];

            bitmap[b / 8] &= ~(1 << (b % 8));
            inodes[idx].blocks[i] = 0;
        }
    }

    inodes[idx].is_used = false;
    inodes[idx].size = 0;

    memset(inodes[idx].name, 0, FS_MAX_FILENAME);

    flush_inodes();
    flush_bitmap();

    return 0;
}

// 5p.
int fs_stat(const char* path) { 

    int idx = resolve_path(path);
    if (idx < 0) return -1;
    
    printf("name: %s\n", inodes[idx].name);

    printf("type: %s\n", inodes[idx].is_dir ? "directory" : "file");

    printf("size: %u bytes\n", inodes[idx].size);

    return 0;
}