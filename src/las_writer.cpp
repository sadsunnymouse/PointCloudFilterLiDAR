#include "las_writer.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace
{

    // Переводит реальную координату (double) обратно в сырое int32_t с округлением и проверкой границ
    bool encodeCoordinate(double value, double offset, double scale, int32_t &out_raw)
    {
        if (!std::isfinite(value))
        {
            return false;
        }

        const double scaled = (value - offset) / scale;
        if (!std::isfinite(scaled))
        {
            return false;
        }

        const double min_i32 = static_cast<double>(std::numeric_limits<int32_t>::min());
        const double max_i32 = static_cast<double>(std::numeric_limits<int32_t>::max());
        if (scaled < min_i32 || scaled > max_i32)
        {
            return false;
        }

        const long long rounded = std::llround(scaled);
        if (rounded < std::numeric_limits<int32_t>::min() ||
            rounded > std::numeric_limits<int32_t>::max())
        {
            return false;
        }

        out_raw = static_cast<int32_t>(rounded);
        return true;
    }

} // namespace

LasWriter::~LasWriter()
{
    if (file_.is_open())
    {
        close();
    }
}

bool LasWriter::open(const std::string &filepath, const LasHeader &template_header)
{
    if (file_.is_open())
    {
        if (!close())
        {
            return false;
        }
    }

    header_ = template_header;
    last_error_.clear();
    points_written_ = 0;
    has_bounds_ = false;
    raw_buffer_.clear();

    // 1. Проверяем масштабные коэффициенты (на них будем делить при кодировании)
    if (header_.x_scale_factor == 0.0 ||
        header_.y_scale_factor == 0.0 ||
        header_.z_scale_factor == 0.0)
    {
        last_error_ = "Некорректный масштабный коэффициент в шаблонном заголовке (не может быть равен нулю).";
        return false;
    }

    // 2. Готовим заголовок выходного файла (LAS 1.2, Format 3, без VLR)
    std::memcpy(header_.file_signature, "LASF", 4);
    header_.version_major = 1;
    header_.version_minor = 2;
    header_.header_size = static_cast<uint16_t>(sizeof(LasHeader));
    header_.offset_to_point_data = static_cast<uint32_t>(sizeof(LasHeader));
    header_.number_of_vlrs = 0;
    header_.point_data_format_id = 3;
    header_.point_data_record_length = static_cast<uint16_t>(sizeof(RawPoint));

    // Обнуляем счётчики и границы — они будут накоплены в процессе writeChunk()
    header_.number_of_point_records = 0;
    std::memset(header_.number_of_points_by_return, 0, sizeof(header_.number_of_points_by_return));
    header_.min_x = header_.max_x = 0.0;
    header_.min_y = header_.max_y = 0.0;
    header_.min_z = header_.max_z = 0.0;

    // 3. Открываем выходной файл в бинарном режиме с перезаписью (trunc)
    file_.open(filepath, std::ios::binary | std::ios::trunc);
    if (!file_.is_open())
    {
        last_error_ = "Не удалось открыть выходной файл для записи: " + filepath;
        return false;
    }

    // 4. Записываем 227 байт заголовка-заглушки, чтобы точки сразу легли с байта 227
    file_.write(reinterpret_cast<const char *>(&header_), sizeof(LasHeader));
    if (!file_)
    {
        last_error_ = "Не удалось записать заголовок-заглушку LAS.";
        file_.close();
        return false;
    }

    return true;
}

bool LasWriter::writeChunk(const std::vector<Point3D> &batch)
{
    last_error_.clear();

    if (!file_.is_open())
    {
        last_error_ = "Выходной файл не открыт.";
        return false;
    }

    if (batch.empty())
    {
        return true;
    }

    const uint32_t max_u32 = std::numeric_limits<uint32_t>::max();
    if (batch.size() > static_cast<std::size_t>(max_u32 - points_written_))
    {
        last_error_ = "Количество точек превышает лимит uint32_t формата LAS 1.2.";
        return false;
    }

    const std::size_t bytes_to_write = batch.size() * sizeof(RawPoint);
    raw_buffer_.resize(bytes_to_write);

    for (std::size_t i = 0; i < batch.size(); ++i)
    {
        const Point3D &p = batch[i];
        RawPoint raw{};

        if (!encodeCoordinate(p.x, header_.x_offset, header_.x_scale_factor, raw.x) ||
            !encodeCoordinate(p.y, header_.y_offset, header_.y_scale_factor, raw.y) ||
            !encodeCoordinate(p.z, header_.z_offset, header_.z_scale_factor, raw.z))
        {
            last_error_ = "Переполнение координаты при кодировании точки #" + std::to_string(static_cast<uint64_t>(points_written_) + i);
            return false;
        }

        raw.intensity = p.intensity;

        // Упаковываем 4 поля обратно в один байт flags (биты 0..2, 3..5, 6, 7)
        raw.flags = static_cast<uint8_t>(
            (p.return_number & 0x07) | ((p.number_of_returns & 0x07) << 3) | ((p.scan_direction_flag & 0x01) << 6) | ((p.edge_of_flight_line & 0x01) << 7));

        raw.classification = p.classification;
        raw.scan_angle_rank = p.scan_angle_rank;
        raw.user_data = p.user_data;
        raw.point_source_id = p.point_source_id;
        raw.gps_time = p.gps_time;
        raw.red = p.red;
        raw.green = p.green;
        raw.blue = p.blue;

        std::memcpy(raw_buffer_.data() + i * sizeof(RawPoint), &raw, sizeof(RawPoint));

        // Обновляем статистику отражений (в LAS 1.2 массив рассчитан на номера 1..5)
        if (p.return_number >= 1 && p.return_number <= 5)
        {
            ++header_.number_of_points_by_return[p.return_number - 1];
        }

        // Обновляем границы min/max выходного облака
        if (!has_bounds_)
        {
            header_.min_x = header_.max_x = p.x;
            header_.min_y = header_.max_y = p.y;
            header_.min_z = header_.max_z = p.z;
            has_bounds_ = true;
        }
        else
        {
            header_.min_x = std::min(header_.min_x, p.x);
            header_.max_x = std::max(header_.max_x, p.x);
            header_.min_y = std::min(header_.min_y, p.y);
            header_.max_y = std::max(header_.max_y, p.y);
            header_.min_z = std::min(header_.min_z, p.z);
            header_.max_z = std::max(header_.max_z, p.z);
        }
    }

    // Записываем весь подготовленный чанк одним вызовом write()
    file_.write(raw_buffer_.data(), static_cast<std::streamsize>(bytes_to_write));
    if (!file_)
    {
        last_error_ = "Не удалось записать чанк точек в выходной файл.";
        return false;
    }

    points_written_ += static_cast<uint32_t>(batch.size());
    return true;
}

bool LasWriter::close()
{
    if (!file_.is_open())
    {
        return true;
    }

    header_.number_of_point_records = points_written_;

    // Возвращаем курсор записи в начало файла, перезаписываем итоговый заголовок и сбрасываем буфер
    file_.seekp(0, std::ios::beg);
    file_.write(reinterpret_cast<const char *>(&header_), sizeof(LasHeader));
    file_.flush();
    file_.close();

    if (!file_)
    {
        last_error_ = "Не удалось записать итоговый заголовок LAS при закрытии файла.";
        return false;
    }

    return true;
}

bool LasWriter::isOpen() const
{
    return file_.is_open();
}

const LasHeader &LasWriter::header() const
{
    return header_;
}

const std::string &LasWriter::lastError() const
{
    return last_error_;
}

uint32_t LasWriter::pointsWritten() const
{
    return points_written_;
}