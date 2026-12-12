#include <iostream>
#include <fstream>
#include <cstdint>
#include <vector>
#include <cmath>
#include <algorithm>

// Читаем байты из файла
static bool load_file_bytes(const char* path, unsigned char* headers, const int size) {
    std::ifstream file(path, std::ios::binary);

    if (!file) { return false; }

    file.read(reinterpret_cast<char*>(headers), size);
    return true;
}

// Собираем число из байтов
uint32_t bytes_to_int(unsigned char* headers, int position, int size) {
    uint32_t number = 0;

    for (int i = 0; i < size; i++) {
        number = number + (uint32_t(headers[position + i]) << (8 * i));
    }

    return number;
}

// Храним данные одного пикселя
struct Pixel {
    int R;
    int G;
    int B;
    double Y;
};

// Создаем класс для работы с изображением
class Bitmap {
private:
    int width;
    int height;
    std::vector<Pixel> pixels;

public:

    // Читаем заголовок картинки
    bool Load(const char* path) {
        unsigned char headers[54] = {};

        if (!load_file_bytes(path, headers, 54)) {
            return false;
        }

        if (headers[0] != 'B' || headers[1] != 'M') {
            return false;
        }

        uint32_t offset = bytes_to_int(headers, 10, 4);
        uint32_t header_size = bytes_to_int(headers, 14, 4);
        width = bytes_to_int(headers, 18, 4);
        height = bytes_to_int(headers, 22, 4);
        int bits = bytes_to_int(headers, 28, 2);
        int compression = bytes_to_int(headers, 30, 4);

        // Проверяем формат картинки
        if (width <= 0 || height == 0 || header_size < 40 || compression != 0) {
            return false;
        }

        if (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32) {
            return false;
        }

        // Определяем порядок строк
        bool bottom_up = height > 0;

        if (height < 0) {
            height = -height;
        }

        int64_t row_size = (int64_t(width) * bits + 31) / 32 * 4;

        pixels.resize(size_t(width) * height);

        std::ifstream file(path, std::ios::binary);

        if (!file) {
            return false;
        }

        // Читаем все пиксели картинки
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                int row = y;

                if (bottom_up) {
                    row = height - 1 - y;
                }

                int64_t position = offset + row * row_size + int64_t(x) * bits / 8;

                file.seekg(position);

                unsigned char color[3];

                if (bits == 24 || bits == 32) {
                    file.read(reinterpret_cast<char*>(color), 3);
                }
                else {
                    unsigned char value;

                    file.read(reinterpret_cast<char*>(&value), 1);

                    if (!file) {
                        return false;
                    }

                    int shift = 8 - bits - (int64_t(x) * bits % 8);
                    int index = (value >> shift) & ((1 << bits) - 1);

                    file.seekg(14LL + header_size + index * 4);
                    file.read(reinterpret_cast<char*>(color), 3);
                }

                if (!file) {
                    return false;
                }

                // Записываем цвета и считаем яркость
                Pixel p;

                p.R = color[2];
                p.G = color[1];
                p.B = color[0];

                p.Y = 0.2126 * p.R + 0.7152 * p.G + 0.0722 * p.B;

                pixels[size_t(y) * width + x] = p;
            }
        }

        return true;
    }

    // Получаем пиксель по координатам
    Pixel GetPixel(int x, int y) const {
        return pixels[size_t(y) * width + x];
    }

    // Считаем гистограмму канала
    void Histogram(char channel, int hist[256]) const {
        for (int i = 0; i < 256; i++) {
            hist[i] = 0;
        }

        for (size_t i = 0; i < pixels.size(); i++) {
            int value = 0;

            if (channel == 'R') {
                value = pixels[i].R;
            }
            else if (channel == 'G') {
                value = pixels[i].G;
            }
            else if (channel == 'B') {
                value = pixels[i].B;
            }
            else {
                value = int(std::round(pixels[i].Y));
            }

            hist[value]++;
        }
    }

    // Считаем среднее значение канала
    double Mean(char channel) const {
        double sum = 0;

        for (size_t i = 0; i < pixels.size(); i++) {
            if (channel == 'R') {
                sum = sum + pixels[i].R;
            }
            else if (channel == 'G') {
                sum = sum + pixels[i].G;
            }
            else if (channel == 'B') {
                sum = sum + pixels[i].B;
            }
            else {
                sum = sum + pixels[i].Y;
            }
        }

        return sum / pixels.size();
    }

    // Находим медиану по гистограмме
    double Median(char channel) const {
        int hist[256];

        Histogram(channel, hist);

        size_t n = pixels.size();
        size_t count = 0;

        int first = -1;
        int second = 0;

        for (int i = 0; i < 256; i++) {
            count = count + hist[i];

            if (first == -1 && count > (n - 1) / 2) {
                first = i;
            }

            if (count > n / 2) {
                second = i;
                break;
            }
        }

        return (first + second) / 2.0;
    }

    // Оцениваем экспозицию картинки
    void Exposure() const {
        std::cout << "Exposure" << std::endl;
        std::cout << "Mean Y: " << Mean('Y') << std::endl;
        std::cout << "Median Y: " << Median('Y') << std::endl;
    }

    // Считаем баланс белого
    void WhiteBalance() {
        double R_avg = Mean('R');
        double G_avg = Mean('G');
        double B_avg = Mean('B');

        double target = std::max(R_avg, std::max(G_avg, B_avg));

        double Kr = 1;
        double Kg = 1;
        double Kb = 1;

        if (R_avg != 0) {
            Kr = target / R_avg;
        }

        if (G_avg != 0) {
            Kg = target / G_avg;
        }

        if (B_avg != 0) {
            Kb = target / B_avg;
        }

        // Выводим коэффициенты
        std::cout << "White balance" << std::endl;
        std::cout << "Kr: " << Kr << std::endl;
        std::cout << "Kg: " << Kg << std::endl;
        std::cout << "Kb: " << Kb << std::endl;

        // Меняем значения цветов
        for (size_t i = 0; i < pixels.size(); i++) {
            pixels[i].R = int(std::min(255.0, std::round(pixels[i].R * Kr)));
            pixels[i].G = int(std::min(255.0, std::round(pixels[i].G * Kg)));
            pixels[i].B = int(std::min(255.0, std::round(pixels[i].B * Kb)));

            pixels[i].Y = 0.2126 * pixels[i].R
                        + 0.7152 * pixels[i].G
                        + 0.0722 * pixels[i].B;
        }

        // Выводим среднее и медиану каналов
        std::cout << "Mean R: " << Mean('R') << std::endl;
        std::cout << "Median R: " << Median('R') << std::endl;

        std::cout << "Mean G: " << Mean('G') << std::endl;
        std::cout << "Median G: " << Median('G') << std::endl;

        std::cout << "Mean B: " << Mean('B') << std::endl;
        std::cout << "Median B: " << Median('B') << std::endl;
    }

    // Выводим гистограммы всех каналов
    void PrintHistograms() const {
        int hist_R[256];
        int hist_G[256];
        int hist_B[256];
        int hist_Y[256];

        Histogram('R', hist_R);
        Histogram('G', hist_G);
        Histogram('B', hist_B);
        Histogram('Y', hist_Y);

        std::cout << "Value\tR\tG\tB\tY" << std::endl;

        for (int i = 0; i < 256; i++) {
            std::cout << i << '\t'
                      << hist_R[i] << '\t'
                      << hist_G[i] << '\t'
                      << hist_B[i] << '\t'
                      << hist_Y[i] << std::endl;
        }
    }
};

int main(const int argc, char** argv) {

    // Получаем путь к файлу
    const char* path = argc > 1 ? argv[1] : "image.bmp";

    Bitmap bitmap;

    if (!bitmap.Load(path)) {
        return 1;
    }

    // Получаем первый пиксель
    Pixel p = bitmap.GetPixel(0, 0);

    std::cout << "R: " << p.R
              << " G: " << p.G
              << " B: " << p.B
              << " Y: " << p.Y << std::endl;

    // Оцениваем исходную картинку
    bitmap.Exposure();
    bitmap.PrintHistograms();

    // Считаем баланс белого
    bitmap.WhiteBalance();

    // Выводим гистограммы после изменения цветов
    bitmap.PrintHistograms();

    return 0;
}