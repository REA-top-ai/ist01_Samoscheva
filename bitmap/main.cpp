#include <iostream>
#include <fstream>
#include <cstdint>

// Читаем байты из файла
static bool load_file_bytes(const char* path, unsigned char* headers, const int size) {
    std::ifstream file(path, std::ios::binary);

    if (!file) { return false; }

    file.read(reinterpret_cast<char*>(headers), size);
    return true;
}

// Собираем число из нескольких байтов
uint32_t bytes_to_int(unsigned char* headers, int position, int size) {
    uint32_t number = 0;

    for (int i = 0; i < size; i++) {
        number = number + (uint32_t(headers[position + i]) << (8 * i));
    }

    return number;
}

int main(const int argc, char** argv) {

    // Получаем путь к файлу
    const char* path = argc > 1 ? argv[1] : "image.bmp";

    // Читаем заголовок
    unsigned char headers[54];

    if (!load_file_bytes(path, headers, 54)) {
        return 1;
    }

    if (headers[0] != 'B' || headers[1] != 'M') {
        return 1;
    }

    // Получаем данные из заголовка
    uint32_t file_size = bytes_to_int(headers, 2, 4);
    uint32_t offset = bytes_to_int(headers, 10, 4);
    uint32_t header_size = bytes_to_int(headers, 14, 4);
    int32_t width = bytes_to_int(headers, 18, 4);
    int32_t height = bytes_to_int(headers, 22, 4);
    uint32_t planes = bytes_to_int(headers, 26, 2);
    uint32_t bits = bytes_to_int(headers, 28, 2);
    uint32_t compression = bytes_to_int(headers, 30, 4);
    uint32_t image_size = bytes_to_int(headers, 34, 4);
    int32_t x_pixels = bytes_to_int(headers, 38, 4);
    int32_t y_pixels = bytes_to_int(headers, 42, 4);
    uint32_t colors = bytes_to_int(headers, 46, 4);
    uint32_t important_colors = bytes_to_int(headers, 50, 4);

    // Выводим данные заголовка
    std::cout << "Signature: " << headers[0] << headers[1] << std::endl;
    std::cout << "File size: " << file_size << std::endl;
    std::cout << "Offset: " << offset << std::endl;
    std::cout << "Header size: " << header_size << std::endl;
    std::cout << "Width: " << width << std::endl;
    std::cout << "Height: " << height << std::endl;
    std::cout << "Planes: " << planes << std::endl;
    std::cout << "Bits per pixel: " << bits << std::endl;
    std::cout << "Compression: " << compression << std::endl;
    std::cout << "Image size: " << image_size << std::endl;
    std::cout << "XpixelsPerM: " << x_pixels << std::endl;
    std::cout << "YpixelsPerM: " << y_pixels << std::endl;
    std::cout << "ColorsUsed: " << colors << std::endl;
    std::cout << "ColorsImportant: " << important_colors << std::endl;

    // Проверяем формат изображения
    if (width <= 0 || height == 0 || header_size < 40 || compression != 0) {
        return 1;
    }

    if (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32) {
        return 1;
    }

    // Считаем количество строк и размер одной строки
    int64_t rows = height;

    if (rows < 0) {
        rows = -rows;
    }

    int64_t row_size = (int64_t(width) * bits + 31) / 32 * 4;

    // Задаем координаты углов
    int x[4] = {0, width - 1, 0, width - 1};
    int64_t y[4] = {0, 0, rows - 1, rows - 1};

    const char* names[4] = {
        "Top left",
        "Top right",
        "Bottom left",
        "Bottom right"
    };

    // Открываем файл для чтения цветов
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        return 1;
    }

    // Находим каждый угол
    for (int i = 0; i < 4; i++) {
        int64_t row = y[i];

        if (height > 0) {
            row = rows - 1 - y[i];
        }

        int64_t position = offset + row * row_size + int64_t(x[i]) * bits / 8;

        unsigned char color[3];

        file.seekg(position);

        // Читаем цвет пикселя
        if (bits == 24 || bits == 32) {
            file.read(reinterpret_cast<char*>(color), 3);
        }
        else {
            unsigned char value;
            file.read(reinterpret_cast<char*>(&value), 1);

            if (!file) {
                return 1;
            }

            // Находим цвет в палитре
            int shift = 8 - bits - (int64_t(x[i]) * bits % 8);
            int index = (value >> shift) & ((1 << bits) - 1);

            file.seekg(14LL + header_size + index * 4);
            file.read(reinterpret_cast<char*>(color), 3);
        }

        if (!file) {
            return 1;
        }

        // Выводим цвет угла
        std::cout << names[i]
                  << " R: " << int(color[2])
                  << " G: " << int(color[1])
                  << " B: " << int(color[0])
                  << std::endl;
    }

    return 0;
}