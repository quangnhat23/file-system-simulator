#include "fs_ops.hpp"
#include <sstream>

int main() {
    init_disk();
    std::string line;
    std::cout << "File System Simulator (C++)\nType EXIT to quit.\n";

    while (true) {
        std::cout << "Command> ";
        if (!getline(std::cin, line)) break;
        if (line == "EXIT" || line == "exit"){ 
          final_report();
          break;
        };

        std::stringstream ss(line);
        std::string cmd, arg1, arg2;
        ss >> cmd >> arg1 >> arg2;

        if (cmd == "CREATE") create_file_or_dir(arg1[0], arg2);
        else if (cmd == "OPEN") open_file(arg1, arg2);
        else if (cmd == "WRITE") {
            int fd; std::string data;
            ss.clear(); ss.str(line.substr(6)); ss >> fd; getline(ss, data);
            data.erase(0, data.find_first_not_of(" '\""));
            write_file(fd, data);
        }
        else if (cmd == "READ") {
            int fd, n; ss >> fd >> n; read_file(fd, n);
        }
        else if (cmd == "SEEK") {
            int fd, offset, base; ss >> fd >> offset >> base;
            seek_file(fd, offset, base);
        }
        else if (cmd == "CLOSE") { int fd; ss >> fd; close_file(fd); }
        else std::cout << "Unknown command.\n";
    }

    std::cout << "Exiting...\n";
    return 0;
}


