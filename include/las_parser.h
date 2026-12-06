#ifndef LAS_PARSER_HPP
#define LAS_PARSER_HPP

#include <iostream>
#include <fstream>
#include <vector>
#include <cstddef>

#include <las_types.h>
std::string readFixedString(const char *data, std::size_t max_len);

class LasParser
{
public:
    bool open(const std::string &filepath);
    bool isOpen() const;

    const LasHeader &header() const;
    const std::string &lastError() const;
    bool readAllPoints(std::vector<Point3D> &out_points);

private:
    std::ifstream file_;
    LasHeader header_{};
    std::string last_error_;
};

#endif