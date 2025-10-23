#ifndef FS_OPS_HPP
#define FS_OPS_HPP

#include "disk.hpp"

// File system functions
void create_file_or_dir(char ftype, const std::string& path);
void delete_path(const std::string& path);
int open_file(const std::string& mode, const std::string& path);
void close_file(int fd);
void write_file(int fd, const std::string& data);
void read_file(int fd, int num_bytes);
void seek_file(int fd, int offset, int base);
void final_report();


#endif

