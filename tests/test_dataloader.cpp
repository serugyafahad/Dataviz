#include "DataLoader.hpp"
#include "DataProcessor.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
int main() {
    const char* path = "test_dataloader.csv";
    { std::ofstream out(path, std::ios::binary); out << "name,score,\nA,7,\n"; }
    auto rows = DataLoader::loadCSV(path);
    assert(rows.size() == 2 && rows[0].size() == 3);
    assert(rows[1][0] == "A" && rows[1][2].empty());
    { std::ofstream out(path, std::ios::binary); out << "\xEF\xBB\xBF" << "\"X\",\"Y\",\"Z\"\r\n\"-4\",\"-3.8\",\"0\"\r\n\"25.641\",\"26.924\",\"24.76\"\r\n"; }
    rows = DataLoader::loadCSV(path);
    assert(rows.size() == 3 && rows[0] == DataLoader::Row({"X","Y","Z"}));
    assert(rows[1] == DataLoader::Row({"-4","-3.8","0"}));
    auto values = DataProcessor::toNumeric(DataProcessor::getColumn(rows,0),false);
    assert(values.size() == 2 && values[0] == -4 && values[1] == 25.641);
    { std::ofstream out(path, std::ios::binary); out << "\"a,b\",\"say \"\"hello\"\"\",\"line1\nline2\",\r\n"; }
    rows = DataLoader::loadCSV(path);
    assert(rows.size() == 1 && rows[0].size() == 4);
    assert(rows[0][0] == "a,b" && rows[0][1] == "say \"hello\"" && rows[0][2] == "line1\nline2" && rows[0][3].empty());
    { std::ofstream out(path); out << "\"unfinished"; }
    bool malformed = false;
    try { DataLoader::loadCSV(path); } catch (const std::runtime_error&) { malformed = true; }
    assert(malformed);
    std::remove(path);
    bool threw = false;
    try { DataLoader::loadCSV("no_such_csv_file_763929.csv"); }
    catch (const std::runtime_error&) { threw = true; }
    assert(threw);
    std::cout << "DataLoader tests passed.\n";
}
