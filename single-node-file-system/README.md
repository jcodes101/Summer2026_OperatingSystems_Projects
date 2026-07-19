[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/f_lB47kx)

commands to run:

    +   echo "format
        mkdir /foo
        create /foo/bar.txt
        ls /foo" | docker run -i -v ${PWD}:/data fs ./fs_shell /data/disk.img

    +   echo "format" | docker run -i -v ${PWD}:/data fs ./fs_shell /data/disk.img

    +   echo "format
        mkdir /foo
        create /foo/bar.txt
        write /foo/bar.txt hello world
        read /foo/bar.txt 11 0
        stat /foo/bar.txt
        delete /foo/bar.txt
        ls /foo" | docker run -i -v ${PWD}:/data fs ./fs_shell /data/disk.img

1. documentation of (fs.cpp)
   - an actual OS file system stores all files on an actual physical disk or some other type of storage component. the "disk" in this project has a a 1MB amount of space, and one thing i learned in this project is that without structure it is just a glop of bytes, and program is to give it structure. like placing metadata in a designated place, where file data lives, how to keep track of what space is free, and how to find things by name.

5a. all of the _#includes_

    - "fs.h" | has function signatures and constants, provided

    - <cstdint> | provides uint32_t and uint8_t which are fixed sized int types

    - <cstring> | allows the use of memset, memcpy, strcmp, strncpy, strtok, strrchr

    - <cstdio> | allows the leverage of functions like fopen, fclose, fread, fwrite, fseek, fflush, printf

    - <string> | used for string helpers

5b. constants and layout

    #define BLOCK_SIZE 512

        ^ the disk is divided into 512 byte chunks (they called blocks) and these chucks are allocated as a whole at a time

    #define INODE_COUNT 128

        ^ this is for how many files the fs supports, 128 files and directories total

    #define TOTAL_BLOCKS (FS_DISK_SIZE / BLOCK_SIZE)

        ^ so... 1MB divided by 512 bytes = 2048 total chunks/blocks that is on the disk

    #define SUPERBLOCK_OFFSET 0
    #define INODE_TABLE_OFFSET BLOCK_SIZE
    #define BITMAP_OFFSET (INODE_TABLE_OFFSET + INODE_COUNT * sizeof(Inode))
    #define DATA_OFFSET (BITMAP_OFFSET + TOTAL_BLOCKS / 8)

    ^ this is the disk laylout...

        Byte 0:      [ Superblock       ]
        Byte 512:    [ Inode Table      ]  128 inodes back to back
        Byte ~17000: [ Bitmap           ]  one bit per block = 256 bytes
        Byte ~17256: [ Data Blocks      ]  the rest of the disk

5c. superblock

    - the superblock is what is located at byte 0...

    `Byte 0:      [ Superblock       ]`

    ...it is the first piece of info that is read on mount.

    - then the magic number which is the common "magic number" that is used as a placeholder to spot uninitialized or freed memory or crashed programs. when the disk image is opened, it checks if it matches, and if not, that means the file wasn't formatted with the FS and its rejected.

5d. inode

    - first off the purpose of an inode is to describe one file or directory. there are 128 slots fixed in the superblock, and every mkdir or create takes up one slot.

    - when ls is used, it walks the tablle looking for entries whose parent matches the target directory. then the blocks[] array is essentially how the file data is sorted, each entry takes an index in the data block, and empty slots are 0.

    struct Inode {
        bool is_used;
        bool is_dir;
        char name[FS_MAX_FILENAME];
        uint32_t size;
        int32_t parent;
        uint32_t blocks[8];
    };

    - the `bool is_used;` checks if an inode slot is taken

    - the `bool is_dir;` checks if it a directory or file

    - the `char name[FS_MAX_FILENAME];` this is the name of the filename

    - the `uint32_t size;` this is the size in bytes

    - the `int32_t parent;` the inode index of the parent directory, and -1 for the root

    - the `uint32_t blocks[8];` there are up to 8 data chunk indices where data can stay

5e. im memory state

    - this section is the 4 globals that are on the in-memory copy of the disk.

    - this is efficient because on mount the disk is read into these vars.

    - on every command, these are leveraged IN MEMORY, and on unmount they are written back, and this is faster than needing to look for the disk on any/every change.

    - 0 = free, 1 = used

5f. helpers

    - flush_inodes() <- this seeks into INODE_TABLE_OFFSET and it writes all 128 inodes back to disk, can be called after mkdir or create

    - flush_bitmap() <- goes to BITMAP_OFFSET and it writes the bitmap back to the disk, and is called after any block is allocated

    - alloc_inode() <- this loops through the inode table looking for the slot where is_used == false, and then it returns that index or -1 if it's full

    - alloc_block() <- iteraties through the bitmap looking for 0, and hwne found it flips it to 1 and returns the block index

    - resolve_path() <- this takes a path (example: /data/examples/file.txt), then splits it on "/", and then goes through the inode table split by split. it essentially starts from the root and finds the first token/split and so on.

    - split_path() <- splits the /data/examples/file.txt into a parent with... (/data/examples) and name (file.txt). this is used by mkdir and create to find where to put a new entry and what to name it.

5g. fs_format(const char\* disk_path)

    - this function is leveraged to create a disk from scratch in 4 steps.

        - 1. it opens the file in write mode, and overwrites anything that was there

        - 2. it writes 2048 blocks/chunks of zero that are currently in a blank state.

        - 3. then the superblock is written back at byte 0 with the magic number and the format it expects

        - 4. then lastly, it creates a blank inode table with inode 0 set up as the root directory (which is `parent = -1`, `is_dir = true`, and `name = "/"`)

    - after that process is complete, the disk is a valid empty file system with one directory which is the root.

5h. fs_mount()

    - the purpose of this function is to open an existing disk, and then load it into memory...

        - 1. it opens the file with fopen() in read/write mode

        - 2. then it reads the superblock and it checks the magic number, and if it doesn't match, it's rejected

        - 3. lastly, it reads the inode table and bitmap into the in-memory globals

    - however if the file doesn't exist yet, it just returns 0 so the shell can still format to create it

5i. fs_unmount()

    - flushes everything back to the disk and closes the file.

    - it calls flush_inodes() and flush_bitmap() to make sure nothing is lost, and then closes the file pointer and sets it to NULL.

    - this is how data is able to persist on, if the fs_unmount() is skipped over, any changes since the last flush are gone.

5j. fs_mkdir()

    - creates a new directory in 4 steps:

        - 1. split_path to get the parent path and the new directory name

        - 2. resolve_path on the parent to make sure it exists and IS a directory

        - 3. alloc_inode to claim a free inode slot

        - 4. fill in the inode fields and flush to disk

5k. fs_ls()

    - this simply lists the contents of a directory.

    - it resolves the path to get the inode index, then walks the entire inode table printing the name of every inode whose parent field matches, one entry per line to stdout.

5l. fs_create()

    - creates an empty file with no data blocks allocated at all, its similar to fs_mkdir, but is_dir = false, and data blocks only get allocated when something is written

5m. fs_write()

    `int fs_write(const char* path, const void* buf, size_t size, size_t offset)`

    - writes size bytes from buf into the file at path starting at offset. this is where actual data hits the disk.

    - the file's data is stored in blocks, so the write has to figure out which block the offset falls into and write there. if that block hasnt been allocated yet, it claims one with alloc_block() first.


    int block_idx = current_offset / BLOCK_SIZE;
    int block_offset = current_offset % BLOCK_SIZE;

    ^ block_idx is which slot in the inode's blocks[] array you're writing to. block_offset is how far into that block the write starts. so for a 512 byte block, offset 600 would be block 1, byte 88.

    long disk_pos = DATA_OFFSET + inodes[idx].blocks[block_idx] * BLOCK_SIZE + block_offset;
    fseek(disk, disk_pos, SEEK_SET);
    fwrite((const char*)buf + bytes_written, 1, to_write, disk);

    ^ this is how you find the exact byte on disk to write to. DATA_OFFSET is where the data region starts, then you jump forward by however many blocks the inode is using, then land at the right offset within that block.

    - if the write extends past the current file size, the inode's size field gets updated. returns the number of bytes actually written.

5n. fs_read

    `int fs_read(const char* path, void* buf, size_t size, size_t offset)`

    - reads up to size bytes from the file at path starting at offset into buf. nearly identical to fs_write but in reverse instead.

    - two early exits...
        +   if the file doesnt exist -> -1
        +   if offset is already past the end of the file -> 0 (nothing to read)

    - the actual bytes to read is capped at however many bytes are left in the file from the offset:

    size_t to_read_total = inodes[idx].size - offset;
    if (to_read_total > size) to_read_total = size;

    ^ so you never read past the end of the file even if the caller asked for more

    - same block math as fs_write, same disk seek... just fread instead of fwrite. returns the number of bytes actually read.

5o. fs_delete

    `int fs_delete(const char* path)`

    - deletes a file or empty directory at path. three cases that return -1 immediately...
        +   path doesnt exist
        +   trying to delete root (inode 0)
        +   trying to delete a directory that still has children

    `
    if (inodes[idx].is_dir) {
        for (int i = 0; i < INODE_COUNT; i++) {
            if (inodes[i].is_used && (int)inodes[i].parent == idx) {
                return -1;
            }
        }
    }
    `

    ^ walks the entire inode table looking for any entry whose parent is the directory being deleted. if any exist, its not empty so it fails.

    bitmap[b / 8] &= ~(1 << (b % 8));

    ^ this is how you flip a bit back to 0 in the bitmap to free a block. the "~" is a bitwise NOT, it flips the specific bit and AND's it against the byte, clearing just that one bit without touching the others. this is what makes the space reusable for future writes.

    - after freeing all blocks, the inode slot is marked unused and the name is cleared. both inode table and bitmap are flushed to disk.

5p. fs_stat

    `int fs_stat(const char* path)`

    - prints metadata for the entry at path to stdout. the simplest function in the whole file.

    - resolves the path to get the inode index, then prints three fields directly from the inode struct...
        +   name -> the filename stored in inode.name
        +   type -> "directory" if is_dir is true, "file" otherwise
        +   size -> how many bytes the file currently holds

    printf("name: %s\n", inodes[idx].name);
    printf("type: %s\n", inodes[idx].is_dir ? "directory" : "file");
    printf("size: %u bytes\n", inodes[idx].size);

    ^ the ternary on type is the same pattern as the sort comparator from project 2 -- condition ? value_if_true : value_if_false
