#include <las_parser.h>
#include <iostream>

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

bool LasParser::readAllPoints(std::vector<Point3D> &out_points)
{
    out_points.clear();
    last_error_.clear();
    if (!file_.is_open())
    {
        last_error_ = "Ошибка чтения файла ";
        return false;
    }

    if (header_.point_data_format_id != 3)
    {
        last_error_ = "Неподдерживаемый формат точек. Поддерживается только формат с ID = 3";
        return false;
    }
    if (static_cast<std::size_t>(header_.point_data_record_length) < sizeof(RawPoint))
    {
        last_error_ = "Ошибка длины записи точки";
        return false;
    }

    const std::streamoff extra_bites = static_cast<std::streamoff>(
        static_cast<std::size_t>(header_.point_data_record_length) - sizeof(RawPoint));

    file_.clear();

    file_.seekg(static_cast<std::streamoff>(header_.offset_to_point_data), std::ios::beg);

    if (!file_)
    {
        last_error_ = "Ошибка переноса указателя на позицию начала данных точек";
        return false;
    }

    out_points.reserve(static_cast<size_t>(header_.number_of_point_records));

    for (uint32_t i{}; i < header_.number_of_point_records; ++i)
    {
        RawPoint raw{};
        file_.read(reinterpret_cast<char *>(&raw), sizeof(RawPoint));

        if (!file_ || file_.gcount() != static_cast<std::streamsize>(sizeof(RawPoint)))
        {
            last_error_ = "Непредвиденное EOF при чтении точки № " + std::to_string(i);
            return false;
        }

        if (extra_bites > 0)
        {
            file_.seekg(extra_bites, std::ios::cur);
            if (!file_)
            {
                last_error_ = "Ошибка при переносе указателя после точки №" + std::to_string(i);
                return false;
            }
        }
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

        out_points.push_back(pt);
    }
    return true;
}