#include "DataLoader.hpp"
#include <fstream>
#include <stdexcept>
#include <iterator>

DataLoader::Table DataLoader::loadCSV(const std::string& filePath, char delimiter) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file) throw std::runtime_error("Could not open file: " + filePath);
    std::string input((std::istreambuf_iterator<char>(file)), {});
    if (input.compare(0, 3, "\xEF\xBB\xBF") == 0) input.erase(0, 3);
    Table table;
    Row row;
    std::string cell;
    bool quoted = false, closed = false, started = false;
    auto field = [&] { row.push_back(cell); cell.clear(); closed = false; started = false; };
    auto record = [&] { field(); table.push_back(row); row.clear(); };
    for (std::size_t i = 0; i < input.size(); ++i) {
        char ch = input[i];
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < input.size() && input[i+1] == '"') { cell += '"'; ++i; }
                else { quoted = false; closed = true; }
            } else cell += ch;
        } else if (ch == delimiter) {
            field();
        } else if (ch == '\r' || ch == '\n') {
            if (ch == '\r' && i+1 < input.size() && input[i+1] == '\n') ++i;
            record();
        } else if (closed) {
            if (ch != ' ' && ch != '\t') throw std::runtime_error("Unexpected text after quoted CSV field");
        } else if (ch == '"' && !started) {
            quoted = true; started = true;
        } else {
            cell += ch; started = true;
        }
    }
    if (quoted) throw std::runtime_error("Unterminated quoted CSV field");
    if (started || closed || !row.empty() || !cell.empty()) record();
    return table;
}
