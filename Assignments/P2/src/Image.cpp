#include "Image.h"

#include "stb_image.h"
#include "stb_image_write.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <utility>

Image::Image(int width, int height) {
    if (width < 1 || height < 1)
        throw std::invalid_argument("image width and height must be positive");
    pixels_.assign(height, std::vector<Pixel>(width));
}

int Image::width() const {
    return pixels_.empty() ? 0 : static_cast<int>(pixels_.front().size());
}

int Image::height() const {
    return static_cast<int>(pixels_.size());
}

Pixel& Image::at(int row, int col) {
    return const_cast<Pixel&>(std::as_const(*this).at(row, col));
}

const Pixel& Image::at(int row, int col) const {
    if (row < 0 || row >= height() || col < 0 ||
        static_cast<std::size_t>(col) >= pixels_[row].size()) {
        throw std::out_of_range("pixel (" + std::to_string(row) + ", " +
                                std::to_string(col) + ") is outside the image");
    }
    return pixels_[row][col];
}

Grid& Image::pixels() { return pixels_; }
const Grid& Image::pixels() const { return pixels_; }

std::ostream& operator<<(std::ostream& os, const Image& image) {
    return os << "Image(" << image.width() << " x " << image.height() << ')';
}

Image Image::load(const std::string& filename) {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::unique_ptr<unsigned char, decltype(&stbi_image_free)> data(
        stbi_load(filename.c_str(), &width, &height, &channels, 3), &stbi_image_free);
    if (!data)
        throw std::runtime_error("cannot read image '" + filename + "'");

    Image image(width, height);
    const unsigned char* rgb = data.get();
    for (auto& row : image.pixels_) {
        for (auto& pixel : row) {
            pixel = {rgb[0], rgb[1], rgb[2]};
            rgb += 3;
        }
    }
    return image;
}

void Image::save(const std::string& filename, int jpegQuality) const {
    const int w = width();
    const int h = height();
    if (w == 0 || h == 0)
        throw std::runtime_error("cannot write an empty image to '" + filename + "'");

    std::vector<unsigned char> rgb;
    rgb.reserve(static_cast<std::size_t>(w) * h * 3);
    for (const auto& row : pixels_) {
        if (row.size() != static_cast<std::size_t>(w))
            throw std::runtime_error("cannot write image with uneven rows to '" + filename + "'");
        for (const auto& pixel : row) {
            rgb.push_back(static_cast<unsigned char>(std::clamp(pixel.r, 0, 255)));
            rgb.push_back(static_cast<unsigned char>(std::clamp(pixel.g, 0, 255)));
            rgb.push_back(static_cast<unsigned char>(std::clamp(pixel.b, 0, 255)));
        }
    }

    auto extension = std::filesystem::path(filename).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char ch) { return std::tolower(ch); });
    int written = 0;
    if (extension == ".jpg" || extension == ".jpeg")
        written = stbi_write_jpg(filename.c_str(), w, h, 3, rgb.data(), jpegQuality);
    else if (extension == ".bmp")
        written = stbi_write_bmp(filename.c_str(), w, h, 3, rgb.data());
    else
        written = stbi_write_png(filename.c_str(), w, h, 3, rgb.data(), w * 3);
    if (!written)
        throw std::runtime_error("cannot write image '" + filename + "'");
}

void Image::toGrayscale() {
    for (auto& row : pixels_) {
        for (auto& pixel : row) {
            // Fix the floating-point evaluation order to match the course reference.
            const double luminance = std::fma(0.114, pixel.b,
                std::fma(0.299, pixel.r, 0.587 * pixel.g));
            const int gray = static_cast<int>(luminance);
            pixel = {gray, gray, gray};
        }
    }
}
