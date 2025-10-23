#include "fs_ops.hpp"
#include <sstream>
#include <algorithm>

// Helper: find directory block for given path (create if missing)
static DirBlock* navigate_to_dir(const std::vector<std::string>& parts, bool create_missing, int& dir_block_index) {
    DirBlock* current = static_cast<DirBlock*>(DREAD(0));
    dir_block_index = 0;

    for (size_t i = 0; i < parts.size(); ++i) {
        bool last = (i == parts.size() - 1);
        std::string name = parts[i];
        bool found = false;

        for (auto& e : current->entries) {
            if (e.name == name && e.ftype == 'D') {
                dir_block_index = e.start_block;
                current = static_cast<DirBlock*>(DREAD(e.start_block));
                found = true;
                break;
            }
        }

        if (!found && !last && create_missing) {
            int new_block = allocate_block();
            if (new_block == -1) {
                std::cout << "Error: No free blocks.\n";
                return nullptr;
            }
            DirEntry new_entry{name, 'D', new_block, 0};
            current->entries.push_back(new_entry);
            DWRITE(dir_block_index, current);
            DirBlock* new_dir = new DirBlock();
            DWRITE(new_block, new_dir);
            std::cout << "Auto-created directory '/" << name << "'\n";
            current = new_dir;
            dir_block_index = new_block;
        } else if (!found && last) {
            return current;
        }
    }
    return current;
}

// CREATE
void create_file_or_dir(char ftype, const std::string& path) {
    std::stringstream ss(path);
    std::string segment;
    std::vector<std::string> parts;
    while (getline(ss, segment, '/')) {
        if (!segment.empty()) parts.push_back(segment);
    }
    if (parts.empty()) {
        std::cout << "Error: Invalid path.\n";
        return;
    }

    int dir_block_index = 0;
    DirBlock* parent = navigate_to_dir(parts, true, dir_block_index);
    if (!parent) return;

    std::string name = parts.back();
    for (auto& e : parent->entries) {
        if (e.name == name) {
            std::cout << "Error: '" << name << "' already exists.\n";
            return;
        }
    }

    int new_block = allocate_block();
    if (new_block == -1) {
        std::cout << "Error: No free blocks.\n";
        return;
    }

    DirEntry new_entry{name, ftype, new_block, 0};
    parent->entries.push_back(new_entry);
    DWRITE(dir_block_index, parent);

    if (ftype == 'D') {
        DirBlock* new_dir = new DirBlock();
        DWRITE(new_block, new_dir);
        std::cout << "Directory '" << path << "' created.\n";
    } else {
        DataBlock* file_data = new DataBlock();
        memset(file_data->data, 0, USER_DATA_SIZE);
        file_data->next_block = -1;
        DWRITE(new_block, file_data);
        std::cout << "File '" << path << "' created.\n";
    }
}

//===========================OPEN==========================================
int open_file(const std::string& mode, const std::string& path) {
    char m;
    if (mode == "I") m = 'r';
    else if (mode == "O") m = 'w';
    else if (mode == "U") m = 'u';
    else {
        std::cout << "Error: Invalid mode. Use I, O, or U.\n";
        return -1;
    }

    std::stringstream ss(path);
    std::string segment;
    std::vector<std::string> parts;
    while (getline(ss, segment, '/')) {
        if (!segment.empty()) parts.push_back(segment);
    }

    DirBlock* current = static_cast<DirBlock*>(DREAD(0));
    DirEntry* target = nullptr;

    for (size_t i = 0; i < parts.size(); ++i) {
        bool last = (i == parts.size() - 1);
        std::string name = parts[i];
        bool found = false;

        for (auto& e : current->entries) {
            if (e.name == name) {
                if (last && e.ftype == 'F') target = &e;
                else if (e.ftype == 'D') current = static_cast<DirBlock*>(DREAD(e.start_block));
                found = true;
                break;
            }
        }
        if (!found) {
            std::cout << "Error: File not found.\n";
            return -1;
        }
    }

    if (!target) {
        std::cout << "Error: Not a file.\n";
        return -1;
    }

    OpenFile* of = new OpenFile{target, path, m, 0};
    openFiles.push_back(of);
    int fd = openFiles.size() - 1;
    std::cout << "File '" << path << "' opened (FD " << fd << ", mode=" << m << ")\n";
    return fd;
}

// ===================== WRITE ======================
void write_file(int fd, const std::string& data) {
    if (fd < 0 || fd >= (int)openFiles.size() || openFiles[fd] == nullptr) {
        std::cout << "Error: Invalid FD.\n";
        return;
    }

    OpenFile* f = openFiles[fd];
    if (f->mode == 'r') {
        std::cout << "Error: File not open for writing.\n";
        return;
    }

    DataBlock* db = static_cast<DataBlock*>(DREAD(f->entry->start_block));
    int bytes_to_write = std::min((int)data.size(), USER_DATA_SIZE);
    memcpy(db->data, data.c_str(), bytes_to_write);
    f->entry->size = bytes_to_write;
    DWRITE(f->entry->start_block, db);
    std::cout << "Wrote " << bytes_to_write << " bytes to FD " << fd << ".\n";
}

// ===================== READ ======================
void read_file(int fd, int num_bytes) {
    if (fd < 0 || fd >= (int)openFiles.size() || openFiles[fd] == nullptr) {
        std::cout << "Error: Invalid FD.\n";
        return;
    }

    OpenFile* f = openFiles[fd];
    if (f->mode == 'w') {
        std::cout << "Error: File not open for reading.\n";
        return;
    }

    DataBlock* db = static_cast<DataBlock*>(DREAD(f->entry->start_block));
    int bytes_to_read = std::min(num_bytes, f->entry->size);
    std::string out(db->data, db->data + bytes_to_read);
    std::cout << "Read " << bytes_to_read << " bytes: '" << out << "'\n";
}

// ===================== SEEK ======================
void seek_file(int fd, int offset, int base) {
    if (fd < 0 || fd >= (int)openFiles.size() || openFiles[fd] == nullptr) {
        std::cout << "Error: Invalid FD.\n";
        return;
    }
    OpenFile* f = openFiles[fd];
    int size = f->entry->size;
    int new_offset;

    if (base == 0) new_offset = offset;
    else if (base == 1) new_offset = f->offset + offset;
    else if (base == 2) new_offset = size + offset;
    else {
        std::cout << "Error: Invalid base.\n";
        return;
    }

    if (new_offset < 0) new_offset = 0;
    if (new_offset > size) new_offset = size;
    f->offset = new_offset;
    std::cout << "Seeked FD " << fd << " to offset " << new_offset << ".\n";
}

// ===================== CLOSE ======================
void close_file(int fd) {
    if (fd < 0 || fd >= (int)openFiles.size() || openFiles[fd] == nullptr) {
        std::cout << "Error: Invalid FD.\n";
        return;
    }
    std::cout << "File '" << openFiles[fd]->path << "' closed.\n";
    delete openFiles[fd];
    openFiles[fd] = nullptr;
}

// ===================== FINAL REPORT ======================
void print_dir_recursive(DirBlock* dir, int block_num, const std::string& prefix = "/") {
    for (const auto& e : dir->entries) {
        std::string path = prefix + e.name;
        std::cout << (e.ftype == 'D' ? "D " : "F ") 
                  << path 
                  << " (start=" << e.start_block 
                  << ", size=" << e.size << ")\n";
        if (e.ftype == 'D') {
            DirBlock* subdir = static_cast<DirBlock*>(DREAD(e.start_block));
            if (subdir) print_dir_recursive(subdir, e.start_block, path + "/");
        }
    }
}

void final_report() {
    std::cout << "\n=== FINAL DISK STATE ===\n";
    DirBlock* root = static_cast<DirBlock*>(DREAD(0));
    print_dir_recursive(root, 0);

    std::cout << "\n=== OPEN FILES ===\n";
    for (size_t i = 0; i < openFiles.size(); ++i) {
        if (openFiles[i] != nullptr) {
            std::cout << "FD " << i 
                      << ": " << openFiles[i]->path
                      << ", mode=" << openFiles[i]->mode
                      << ", offset=" << openFiles[i]->offset << "\n";
        } else {
            std::cout << "FD " << i << ": Closed\n";
        }
    }
    std::cout << "=================================\n";
}

