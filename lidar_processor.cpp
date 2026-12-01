#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <cstdint>
#include <iomanip>
using namespace std;

#pragma pack(push, 1)
struct LasHeader
{
    char file_signature[4];                 // 4 байта
    uint16_t file_source_id;                // 2 байта
    uint16_t global_encoding;               // 2 байта
    uint32_t project_id_guid_data_1;        // 4 байта
    uint16_t project_id_guid_data_2;        // 2 байта
    uint16_t project_id_guid_data_3;        // 2 байта
    uint8_t project_id_guid_data_4[8];      // 8 байт
    uint8_t version_major;                  // 1 байт
    uint8_t version_minor;                  // 1 байт
    char system_identifier[32];             // 32 байта
    char generating_software[32];           // 32 байта
    uint16_t file_creation_day_of_year;     // 2 байта
    uint16_t file_creation_year;            // 2 байта
    uint16_t header_size;                   // 2 байта
    uint32_t offset_to_point_data;          // 4 байта
    uint32_t number_of_vlrs;                // 4 байта
    uint8_t point_data_format_id;           // 1 байт
    uint16_t point_data_record_length;      // 2 байта
    uint32_t number_of_point_records;       // 4 байта
    uint32_t number_of_points_by_return[5]; // 20 байт (5 * 4)
    double x_scale_factor;                  // 8 байт
    double y_scale_factor;                  // 8 байт
    double z_scale_factor;                  // 8 байт
    double x_offset;                        // 8 байт
    double y_offset;                        // 8 байт
    double z_offset;                        // 8 байт
    double max_x;                           // 8 байт
    double min_x;                           // 8 байт
    double max_y;                           // 8 байт
    double min_y;                           // 8 байт
    double max_z;                           // 8 байт
    double min_z;                           // 8 байт
};
#pragma pack(pop)

static_assert(sizeof(LasHeader) == 227);

string readFixedString(const char *data, size_t max_len)
{
    size_t len{};
    while (len < max_len && data[len] != '\0')
    {
        ++len;
    }
    return string(data, len);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        cerr << "Неправильно указаны аргументы при запуске\n Используйте образец <путь к исполняемому файлу> <путь к входному файлу> " << endl;
        return 1;
    }

    string input{argv[1]};

    ifstream file(input, ios::binary);

    if (!file.is_open())
    {
        cerr << "Ошибка чтения файла" << endl;
        return 1;
    }
    LasHeader header{};
    file.read(reinterpret_cast<char *>(&header), sizeof(LasHeader));

    if (!file || file.gcount() != static_cast<streamsize>(sizeof(LasHeader)))
    {
        cerr << "Ошибка чтения файла. \n байт прочитано " << file.gcount() << " из " << sizeof(LasHeader) << endl;
    }

    const string signature = readFixedString(header.file_signature, 4);

    if (signature != "LASF")
    {
        cerr << " Неправильная сигнатура " << signature << endl;
        return 1;
    }

    std::cout << "=== LAS Header Info ===\n";
    std::cout << "File Signature:        " << signature << "\n";
    std::cout << "File Source ID:        " << header.file_source_id << "\n";
    std::cout << "Global Encoding:       " << header.global_encoding << "\n";
    std::cout << "Version:               " << static_cast<int>(header.version_major)
              << "." << static_cast<int>(header.version_minor) << "\n";
    std::cout << "System Identifier:     " << readFixedString(header.system_identifier, 32) << "\n";
    std::cout << "Generating Software:   " << readFixedString(header.generating_software, 32) << "\n";
    std::cout << "Creation Date (D/Y):   " << header.file_creation_day_of_year
              << " / " << header.file_creation_year << "\n";
    std::cout << "Header Size:           " << header.header_size << " bytes\n";
    std::cout << "Offset to Point Data:  " << header.offset_to_point_data << " bytes\n";
    std::cout << "Number of VLRs:        " << header.number_of_vlrs << "\n";
    std::cout << "Point Data Format ID:  " << static_cast<int>(header.point_data_format_id) << "\n";
    std::cout << "Point Record Length:   " << header.point_data_record_length << " bytes\n";
    std::cout << "Number of Points:      " << header.number_of_point_records << "\n";

    std::cout << "Points by Return:      ";
    for (size_t i = 0; i < size(header.number_of_points_by_return); ++i)
    {
        std::cout << "[" << (i + 1) << ": " << header.number_of_points_by_return[i] << "] ";
    }
    std::cout << "\n\n";

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Scale Factor (X, Y, Z): "
              << header.x_scale_factor << ", "
              << header.y_scale_factor << ", "
              << header.z_scale_factor << "\n";
    std::cout << "Offset (X, Y, Z):       "
              << header.x_offset << ", "
              << header.y_offset << ", "
              << header.z_offset << "\n";
    std::cout << "X Bounds [Min, Max]:    [" << header.min_x << ", " << header.max_x << "]\n";
    std::cout << "Y Bounds [Min, Max]:    [" << header.min_y << ", " << header.max_y << "]\n";
    std::cout << "Z Bounds [Min, Max]:    [" << header.min_z << ", " << header.max_z << "]\n";

    return 0;
}