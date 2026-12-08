#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "las_parser.hpp"
#include "las_writer.hpp"

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Использование: " << argv[0] << " <входной.las> <выходной.las>\n";
        return 1;
    }

    const std::string input_path = argv[1];
    const std::string output_path = argv[2];

    LasParser parser;
    if (!parser.open(input_path))
    {
        std::cerr << "Ошибка: " << parser.lastError() << "\n";
        return 1;
    }

    const LasHeader &in_hdr = parser.header();

    std::cout << "=== Заголовок входного LAS-файла ===\n";
    std::cout << "Версия формата:        " << static_cast<int>(in_hdr.version_major)
              << "." << static_cast<int>(in_hdr.version_minor) << "\n";
    std::cout << "ПО генерации:          " << readFixedString(in_hdr.generating_software, 32) << "\n";
    std::cout << "Смещение до точек:     " << in_hdr.offset_to_point_data << " байт\n";
    std::cout << "Формат точек (ID):     " << static_cast<int>(in_hdr.point_data_format_id) << "\n";
    std::cout << "Длина записи точки:    " << in_hdr.point_data_record_length << " байт\n";
    std::cout << "Количество точек:      " << in_hdr.number_of_point_records << "\n";

    std::cout << "Точки по отражениям:   ";
    for (std::size_t i = 0; i < std::size(in_hdr.number_of_points_by_return); ++i)
    {
        std::cout << "[" << (i + 1) << ": " << in_hdr.number_of_points_by_return[i] << "] ";
    }
    std::cout << "\n\n";

    LasWriter writer;
    if (!writer.open(output_path, in_hdr))
    {
        std::cerr << "Ошибка: " << writer.lastError() << "\n";
        return 1;
    }

    constexpr std::size_t CHUNK_SIZE = 100'000;
    std::vector<Point3D> chunk;

    uint64_t total_read = 0;
    uint64_t total_written = 0;
    uint64_t chunks_processed = 0;
    std::size_t preview_printed = 0;

    bool has_in_bounds = false;
    double actual_min_x = 0.0, actual_max_x = 0.0;
    double actual_min_y = 0.0, actual_max_y = 0.0;
    double actual_min_z = 0.0, actual_max_z = 0.0;

    std::cout << std::fixed << std::setprecision(2);
    const auto start_time = std::chrono::steady_clock::now();

    while (parser.readNextChunk(chunk, CHUNK_SIZE) > 0)
    {
        ++chunks_processed;

        for (const Point3D &p : chunk)
        {
            if (preview_printed == 0)
            {
                std::cout << "=== Превью первых точек ===\n";
            }
            if (preview_printed < 5)
            {
                std::cout << "#" << preview_printed
                          << " | XYZ: (" << p.x << ", " << p.y << ", " << p.z << ")"
                          << " | Инт.: " << p.intensity
                          << " | Отр.: " << static_cast<int>(p.return_number)
                          << "/" << static_cast<int>(p.number_of_returns)
                          << " | Класс: " << static_cast<int>(p.classification)
                          << " | Угол: " << static_cast<int>(p.scan_angle_rank)
                          << " | RGB: (" << p.red << ", " << p.green << ", " << p.blue << ")\n";
                ++preview_printed;
            }

            if (!has_in_bounds)
            {
                actual_min_x = actual_max_x = p.x;
                actual_min_y = actual_max_y = p.y;
                actual_min_z = actual_max_z = p.z;
                has_in_bounds = true;
            }
            else
            {
                actual_min_x = std::min(actual_min_x, p.x);
                actual_max_x = std::max(actual_max_x, p.x);
                actual_min_y = std::min(actual_min_y, p.y);
                actual_max_y = std::max(actual_max_y, p.y);
                actual_min_z = std::min(actual_min_z, p.z);
                actual_max_z = std::max(actual_max_z, p.z);
            }
        }

        total_read += chunk.size();

        if (!writer.writeChunk(chunk))
        {
            std::cerr << "Ошибка записи: " << writer.lastError() << "\n";
            return 1;
        }
        total_written += chunk.size();
    }

    if (!parser.lastError().empty())
    {
        std::cerr << "Ошибка чтения: " << parser.lastError() << "\n";
        return 1;
    }

    if (!writer.close())
    {
        std::cerr << "Ошибка закрытия: " << writer.lastError() << "\n";
        return 1;
    }

    const auto end_time = std::chrono::steady_clock::now();
    const double elapsed_sec = std::chrono::duration<double>(end_time - start_time).count();

    if (has_in_bounds)
    {
        std::cout << "\n=== Сверка границ входного файла (расчёт vs заголовок) ===\n";
        std::cout << "X: [" << actual_min_x << ", " << actual_max_x << "]"
                  << "  | Заголовок: [" << in_hdr.min_x << ", " << in_hdr.max_x << "]\n";
        std::cout << "Y: [" << actual_min_y << ", " << actual_max_y << "]"
                  << "  | Заголовок: [" << in_hdr.min_y << ", " << in_hdr.max_y << "]\n";
        std::cout << "Z: [" << actual_min_z << ", " << actual_max_z << "]"
                  << "  | Заголовок: [" << in_hdr.min_z << ", " << in_hdr.max_z << "]\n";
    }

    const LasHeader &out_hdr = writer.header();
    std::cout << "\n=== Итоги потоковой обработки ===\n";
    std::cout << "Обработано чанков:     " << chunks_processed << " (размер чанка: " << CHUNK_SIZE << ")\n";
    std::cout << "Прочитано точек:       " << total_read << "\n";
    std::cout << "Записано точек:        " << total_written << "\n";

    if (total_written > 0)
    {
        std::cout << "Границы X на выходе:   [" << out_hdr.min_x << ", " << out_hdr.max_x << "]\n";
        std::cout << "Границы Y на выходе:   [" << out_hdr.min_y << ", " << out_hdr.max_y << "]\n";
        std::cout << "Границы Z на выходе:   [" << out_hdr.min_z << ", " << out_hdr.max_z << "]\n";
    }

    const double bytes_read_mb =
        static_cast<double>(total_read * in_hdr.point_data_record_length) / (1024.0 * 1024.0);
    const double safe_sec = (elapsed_sec > 0.0) ? elapsed_sec : 1e-9;
    const double mpts_per_sec = (static_cast<double>(total_read) / 1e6) / safe_sec;
    const double mb_per_sec = bytes_read_mb / safe_sec;

    std::cout << std::setprecision(4);
    std::cout << "Время обработки:       " << elapsed_sec << " с\n";
    std::cout << std::setprecision(2);
    std::cout << "Скорость потока:       " << mpts_per_sec << " млн точек/с ("
              << mb_per_sec << " МБ/с на чтении)\n";

    return 0;
}