#ifndef LAS_WRITER_HPP
#define LAS_WRITER_HPP

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "las_types.hpp"

class LasWriter
{
public:
    ~LasWriter();

    bool open(const std::string &filepath, const LasHeader &template_header);

    bool writeChunk(const std::vector<Point3D> &batch);

    bool close();

    bool isOpen() const;
    const LasHeader &header() const;
    const std::string &lastError() const;
    uint32_t pointsWritten() const;

private:
    std::ofstream file_;
    LasHeader header_{};
    std::string last_error_;
    uint32_t points_written_ = 0;
    bool has_bounds_ = false;
    std::vector<char> raw_buffer_;
};

#endif // LAS_WRITER_HPP