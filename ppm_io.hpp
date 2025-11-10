#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstdint>
#include <limits>

namespace ppm {

using Matrix = std::vector<std::vector<uint8_t>>;

struct PPMImage {
    Matrix R, G, B;
    int width;
    int height;
};

// Read a binary PPM (P6) file and return 3 matrices for R, G, and B
inline PPMImage read(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open file: " + filename);

    std::string magic;
    file >> magic;
    if (magic != "P6")
        throw std::runtime_error("Unsupported format: " + magic);

    // Skip comments
    char c;
    while (file >> std::ws && file.peek() == '#')
        file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    int width, height, maxval;
    file >> width >> height >> maxval;
    if (maxval != 255)
        throw std::runtime_error("Only 8-bit PPMs (maxval=255) are supported");

    file.get(c); // consume single whitespace after header

    PPMImage img;
    img.width = width;
    img.height = height;
    img.R.assign(height, std::vector<uint8_t>(width));
    img.G.assign(height, std::vector<uint8_t>(width));
    img.B.assign(height, std::vector<uint8_t>(width));

    std::vector<uint8_t> buffer(width * height * 3);
    file.read(reinterpret_cast<char*>(buffer.data()), buffer.size());

    if (!file)
        throw std::runtime_error("Error reading pixel data");

    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            size_t idx = (y * width + x) * 3;
            img.R[y][x] = buffer[idx];
            img.G[y][x] = buffer[idx + 1];
            img.B[y][x] = buffer[idx + 2];
        }

    return img;
}

// Write 3 matrices (R, G, B) into a binary PPM (P6) image
inline void write(const std::string& filename, const Matrix& R, const Matrix& G, const Matrix& B) {
    if (R.empty() || G.empty() || B.empty())
        throw std::runtime_error("Empty matrices");

    int height = R.size();
    int width = R[0].size();

    // Basic validation
    if (G.size() != height || B.size() != height ||
        G[0].size() != width || B[0].size() != width)
        throw std::runtime_error("Matrix size mismatch");

    std::ofstream file(filename, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open file for writing: " + filename);

    file << "P6\n" << width << " " << height << "\n255\n";

    std::vector<uint8_t> buffer(width * height * 3);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            size_t idx = (y * width + x) * 3;
            buffer[idx]     = R[y][x];
            buffer[idx + 1] = G[y][x];
            buffer[idx + 2] = B[y][x];
        }

    file.write(reinterpret_cast<char*>(buffer.data()), buffer.size());
}
} // namespace ppm
