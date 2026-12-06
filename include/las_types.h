#ifndef LAS_TYPES_HPP
#define LAS_TYPES_HPP
#include <iostream>
#include <cstdint>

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

struct RawPoint
{
    int32_t x;
    int32_t y;
    int32_t z;
    uint16_t intensity;
    uint8_t flags;
    uint8_t classification;
    int8_t scan_angle_rank;
    uint8_t user_data;
    uint16_t point_source_id;
    double gps_time;
    uint16_t red;
    uint16_t green;
    uint16_t blue;
};
#pragma pack(pop)
static_assert(sizeof(LasHeader) == 227, "Размер LasHeader должен быть 227 байт");
static_assert(sizeof(RawPoint) == 34, "Размер RawPoint должен быть 34 байта");

struct Point3D
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double gps_time = 0.0;
    uint16_t intensity = 0;
    uint16_t point_source_id = 0;
    uint16_t red = 0;
    uint16_t green = 0;
    uint16_t blue = 0;
    uint8_t return_number = 0;
    uint8_t number_of_returns = 0;
    uint8_t scan_direction_flag = 0;
    uint8_t edge_of_flight_line = 0;
    uint8_t classification = 0;
    int8_t scan_angle_rank = 0;
    uint8_t user_data = 0;
};

#endif