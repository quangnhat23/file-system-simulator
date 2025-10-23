#include "disk.hpp"

std::vector<void*> disk(DISK_BLOCKS, nullptr);
std::vector<OpenFile*> openFiles;

void init_disk() {
    disk.assign(DISK_BLOCKS, nullptr);
    DirBlock* root = new DirBlock();
    disk[0] = root;
    std::cout << "Disk initialized with " << DISK_BLOCKS << " blocks.\n";
}

void DWRITE(int block_num, void* data) {
    if (block_num < 0 || block_num >= DISK_BLOCKS) return;
    disk[block_num] = data;
}

void* DREAD(int block_num) {
    if (block_num < 0 || block_num >= DISK_BLOCKS) return nullptr;
    return disk[block_num];
}

int allocate_block() {
    for (int i = 1; i < DISK_BLOCKS; ++i) {
        if (disk[i] == nullptr) return i;
    }
    return -1; // No free blocks
}

void free_block(int block_num) {
    if (block_num > 0 && block_num < DISK_BLOCKS) {
        disk[block_num] = nullptr;
    }
}

