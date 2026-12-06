#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
#include <las_parser.h>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Ошибка аргументов командной строки" << std::endl;
        return 1;
    }
    std::string path = argv[1];

    LasParser parser;
    if (!parser.open(path))
    {
        std::cerr << parser.lastError() << std::endl;
    }
    const LasHeader &hdr = parser.header();

    std::cout << "=== LAS Header Info ===\n";
    std::cout << "Version:               " << static_cast<int>(hdr.version_major)
              << "." << static_cast<int>(hdr.version_minor) << "\n";
    std::cout << "Generating Software:   " << readFixedString(hdr.generating_software, 32) << "\n";
    std::cout << "Offset to Point Data:  " << hdr.offset_to_point_data << " bytes\n";
    std::cout << "Point Data Format ID:  " << static_cast<int>(hdr.point_data_format_id) << "\n";
    std::cout << "Point Record Length:   " << hdr.point_data_record_length << " bytes\n";
    std::cout << "Number of Points:      " << hdr.number_of_point_records << "\n";

    std::cout << "Points by Return:      ";
    for (std::size_t i = 0; i < std::size(hdr.number_of_points_by_return); ++i)
    {
        std::cout << "[" << (i + 1) << ": " << hdr.number_of_points_by_return[i] << "] ";
    }
    std::cout << "\n\n";

    std::vector<Point3D> points;
    if (!parser.readAllPoints(points))
    {
        std::cerr << "Error: " << parser.lastError() << "\n";
        return 1;
    }

    std::cout << "Successfully decoded " << points.size() << " points.\n\n";

    std::cout << std::fixed << std::setprecision(2);

    const std::size_t preview_count = std::min<std::size_t>(5, points.size());
    std::cout << "=== First " << preview_count << " Points ===\n";

    for (std::size_t i = 0; i < preview_count; ++i)
    {
        const Point3D &p = points[i];
        std::cout << "#" << i
                  << " | XYZ: (" << p.x << ", " << p.y << ", " << p.z << ")"
                  << " | I: " << p.intensity
                  << " | Ret: " << static_cast<int>(p.return_number)
                  << "/" << static_cast<int>(p.number_of_returns)
                  << " | Class: " << static_cast<int>(p.classification)
                  << " | Angle: " << static_cast<int>(p.scan_angle_rank)
                  << " | RGB: (" << p.red << ", " << p.green << ", " << p.blue << ")\n";
    }

    if (!points.empty())
    {
        double actual_min_x = points[0].x, actual_max_x = points[0].x;
        double actual_min_y = points[0].y, actual_max_y = points[0].y;
        double actual_min_z = points[0].z, actual_max_z = points[0].z;

        for (const Point3D &p : points)
        {
            actual_min_x = std::min(actual_min_x, p.x);
            actual_max_x = std::max(actual_max_x, p.x);
            actual_min_y = std::min(actual_min_y, p.y);
            actual_max_y = std::max(actual_max_y, p.y);
            actual_min_z = std::min(actual_min_z, p.z);
            actual_max_z = std::max(actual_max_z, p.z);
        }

        std::cout << "\n=== Bounds Verification (Decoded vs Header) ===\n";
        std::cout << "X: [" << actual_min_x << ", " << actual_max_x << "]"
                  << "  | Header: [" << hdr.min_x << ", " << hdr.max_x << "]\n";
        std::cout << "Y: [" << actual_min_y << ", " << actual_max_y << "]"
                  << "  | Header: [" << hdr.min_y << ", " << hdr.max_y << "]\n";
        std::cout << "Z: [" << actual_min_z << ", " << actual_max_z << "]"
                  << "  | Header: [" << hdr.min_z << ", " << hdr.max_z << "]\n";
    }

    return 0;
}