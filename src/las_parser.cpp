#include "las_parser.hpp"
#include <iostream>
#include <cstring>

std::string readFixedString(const char *data, std::size_t max_len)
{
    std::size_t len = 0;
    while (len < max_len && data[len] != '\0')
    {
        ++len;
    }
    return std::string(data, len);
}

bool LasParser::open(const std::string &filepath)
{
    if (file_.is_open())
    {
        file_.close();
    }

    header_ = LasHeader{};

    raw_buffer_.clear();
    last_error_.clear();

    points_read_ = 0;

    file_.open(filepath, std::ios::binary);

    if (!file_.is_open())
    {
        last_error_ = "Ошибка чтения файла по адресу " + filepath;
        return false;
    }

    file_.read(reinterpret_cast<char *>(&header_), sizeof(LasHeader));
    if (!file_ || file_.gcount() != static_cast<std::streamsize>(sizeof(LasHeader)))
    {
        last_error_ = "Ошибка чтения файла.Байтов прочитано " + std::to_string(file_.gcount()) + " из " + std::to_string(sizeof(LasHeader));

        file_.close();
        return false;
    }

    const std::string signature = readFixedString(header_.file_signature, sizeof(header_.file_signature));

    if (signature != "LASF")
    {
        last_error_ = "Ошибка сигнатуры файла: " + signature + " , ожидалась LASF";
        file_.close();
        return false;
    }

    if (header_.point_data_format_id != 3)
    {
        last_error_ = "Неподдерживаемый формат точек: " + std::to_string(static_cast<int>(header_.point_data_format_id));
        file_.close();
        return false;
    }

    if (static_cast<size_t>(header_.point_data_record_length) < sizeof(RawPoint))
    {
        last_error_ = "Неподдерживаемая Point Data Record Length" + std::to_string(header_.point_data_record_length) + " байт";

        file_.close();
        return false;
    }
    file_.seekg(0, std::ios::end);
    const std::streampos file_size_pos = file_.tellg();
    if (!file_ || file_size_pos < 0)
    {
        last_error_ = "Ошибка размера файла";
        file_.close();
        return false;
    }

    const uint64_t actual_file_size = static_cast<int64_t>(file_size_pos);
    const uint64_t required_size = static_cast<uint64_t>(header_.offset_to_point_data) + static_cast<uint64_t>(header_.number_of_point_records) * static_cast<uint64_t>(header_.point_data_record_length);

    if (actual_file_size < required_size)
    {
        last_error_ = "Ошибка размера файла: " + std::to_string(actual_file_size) + " байт вместо  " + std::to_string(required_size) + " байт";
        file_.close();
        return false;
    }

    file_.seekg(static_cast<std::streampos>(header_.offset_to_point_data), std::ios::beg);
    if (!file_)
    {
        last_error_ = "Ошибка при переведении указателя на позицию начала точек ";
        file_.close();
        return false;
    }

    return true;
}

bool LasParser::isOpen() const
{
    return file_.is_open();
}

const LasHeader &LasParser::header() const
{
    return header_;
}

const std::string &LasParser::lastError() const
{
    return last_error_;
}

size_t LasParser::readNextChunk(std::vector<Point3D> &out_batch, std::size_t max_points)
{
    out_batch.clear();
    last_error_.clear();
    if (!file_.is_open())
    {
        last_error_ = "Ошибка чтения файла ";
        return false;
    }

    if (max_points == 0 || points_read_ >= header_.number_of_point_records)
    {
        return 0;
    }
    const std::size_t remaining = static_cast<std::size_t>(header_.number_of_point_records - points_read_);
    const std::size_t to_read = std::min(max_points, remaining);

    const std::size_t record_len = static_cast<std::size_t>(header_.point_data_record_length);
    const std::size_t bytes_to_read = to_read * record_len;

    raw_buffer_.resize(bytes_to_read);
    file_.read(raw_buffer_.data(), static_cast<std::streamsize>(bytes_to_read));

    if (!file_ || file_.gcount() != static_cast<std::streamsize>(bytes_to_read))
    {
        last_error_ = "Ошибка при чтении сырых данных, количество прочитанных байт отличается от требуемого количества ";
        return 0;
    }

    out_batch.reserve(to_read);

    for (std::size_t i{}; i < to_read; ++i)
    {
        RawPoint raw{};
        std::memcpy(&raw, raw_buffer_.data() + i * record_len, sizeof(RawPoint));

        Point3D pt;
        pt.x = static_cast<double>(raw.x) * header_.x_scale_factor + header_.x_offset;
        pt.y = static_cast<double>(raw.y) * header_.y_scale_factor + header_.y_offset;
        pt.z = static_cast<double>(raw.z) * header_.z_scale_factor + header_.z_offset;

        pt.intensity = raw.intensity;
        pt.return_number = static_cast<uint8_t>(raw.flags & 0x07);
        pt.number_of_returns = static_cast<uint8_t>((raw.flags >> 3) & 0x07);
        pt.scan_direction_flag = static_cast<uint8_t>((raw.flags >> 6) & 0x01);
        pt.edge_of_flight_line = static_cast<uint8_t>((raw.flags >> 7) & 0x01);
        pt.classification = raw.classification;
        pt.scan_angle_rank = raw.scan_angle_rank;
        pt.user_data = raw.user_data;
        pt.point_source_id = raw.point_source_id;
        pt.gps_time = raw.gps_time;
        pt.red = raw.red;
        pt.green = raw.green;
        pt.blue = raw.blue;

        out_batch.push_back(pt);
    }
    points_read_ += static_cast<uint32_t>(to_read);
    return points_read_;
}
