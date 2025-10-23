#ifndef DISK_HPP
#define DISK_HPP

#include <iostream>
#include <vector>
#include <string>
#include <cstring>

// Constants
const int BLOCK_SIZE = 512;
const int USER_DATA_SIZE = 504;
const int DISK_BLOCKS = 100;

// Data structures
struct DirEntry {
    std::string name;
    char ftype; // 'F' or 'D'
    int start_block;
    int size;
};

struct DirBlock {
    std::vector<DirEntry> entries;
};

struct DataBlock {
    char data[USER_DATA_SIZE];
    int next_block;
};

struct OpenFile {
    DirEntry* entry;
    std::string path;
    char mode;   // 'r', 'w', or 'u'
    int offset;
};

// Globals
extern std::vector<void*> disk;
extern std::vector<OpenFile*> openFiles;

// Disk operations
void init_disk();
void DWRITE(int block_num, void* data);
void* DREAD(int block_num);
int allocate_block();
void free_block(int block_num);

#endif

