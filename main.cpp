#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <cmath>

struct RGB {
    unsigned char r, g, b;
};

struct GlitchParams {
    unsigned int seed = 1337;      // Reprodutível: mesma seed = mesmo glitch
    int numSlices = 25;            // Número de faixas/linhas afetadas por deslocamento horizontal
    int maxRowShift = 30;          // Deslocamento máximo de píxeis em linhas
    int channelShiftR = 12;        // Deslocamento horizontal do canal Vermelho (pode ser negativo)
    int channelShiftG = 0;         // Deslocamento horizontal do canal Verde
    int channelShiftB = -12;       // Deslocamento horizontal do canal Azul
    bool wrapEdges = true;         // true = faz wrap-around nas bordas; false = clamp/preenche
};

struct ImageRGB {
    int width = 0;
    int height = 0;
    std::vector<RGB> pixels; // tamanho = width * height, índice = y * width + x

    RGB at(int x, int y, bool wrap) const {
        if (wrap) {
            x = ((x % width) + width) % width;
            y = ((y % height) + height) % height;
            return pixels[y * width + x];
        } else {
            x = std::clamp(x, 0, width - 1);
            y = std::clamp(y, 0, height - 1);
            return pixels[y * width + x];
        }
    }
};

// Lê imagem PPM (suporta P6 binário e P3 ASCII simples)
bool loadPPM(const std::string& filename, ImageRGB& img) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) return false;

    std::string magic;
    file >> magic;
    if (magic != "P6" && magic != "P3") return false;

    auto skipCommentsAndWhitespace = [&](std::ifstream& in) {
        while (in.peek() == '#' || std::isspace(in.peek())) {
            if (in.peek() == '#') {
                std::string dummy;
                std::getline(in, dummy);
            } else {
                in.get();
            }
        }
    };

    skipCommentsAndWhitespace(file);
    file >> img.width;
    skipCommentsAndWhitespace(file);
    file >> img.height;
    skipCommentsAndWhitespace(file);
    int maxVal = 255;
    file >> maxVal;
    file.get(); // consome o whitespace após maxVal

    if (img.width <= 0 || img.height <= 0 || maxVal <= 0) return false;

    img.pixels.resize(static_cast<size_t>(img.width) * img.height);

    if (magic == "P6") {
        std::vector<unsigned char> buffer(static_cast<size_t>(img.width) * img.height * 3);
        if (!file.read(reinterpret_cast<char*>(buffer.data()), buffer.size())) return false;

        for (size_t i = 0; i < img.pixels.size(); ++i) {
            unsigned char r = buffer[i * 3 + 0];
            unsigned char g = buffer[i * 3 + 1];
            unsigned char b = buffer[i * 3 + 2];
            if (maxVal != 255) {
                r = static_cast<unsigned char>(std::round(r * 255.0 / maxVal));
                g = static_cast<unsigned char>(std::round(g * 255.0 / maxVal));
                b = static_cast<unsigned char>(std::round(b * 255.0 / maxVal));
            }
            img.pixels[i] = {r, g, b};
        }
    } else { // P3
        for (size_t i = 0; i < img.pixels.size(); ++i) {
            int r, g, b;
            if (!(file >> r >> g >> b)) return false;
            img.pixels[i] = {
                static_cast<unsigned char>(std::clamp(r * 255 / maxVal, 0, 255)),
                static_cast<unsigned char>(std::clamp(g * 255 / maxVal, 0, 255)),
                static_cast<unsigned char>(std::clamp(b * 255 / maxVal, 0, 255))
            };
        }
    }

    return true;
}

// Guarda imagem em PPM P6 (binário)
bool savePPM(const std::string& filename, const ImageRGB& img) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) return false;

    file << "P6\n" << img.width << " " << img.height << "\n255\n";
    std::vector<unsigned char> buffer(static_cast<size_t>(img.width) * img.height * 3);

    for (size_t i = 0; i < img.pixels.size(); ++i) {
        buffer[i * 3 + 0] = img.pixels[i].r;
        buffer[i * 3 + 1] = img.pixels[i].g;
        buffer[i * 3 + 2] = img.pixels[i].b;
    }

    file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    return static_cast<bool>(file);
}

// Aplica efeito glitch de forma reprodutível
ImageRGB applyGlitch(const ImageRGB& src, const GlitchParams& params) {
    ImageRGB temp = src;
    ImageRGB dst = src;

    std::mt19937 rng(params.seed);
    std::uniform_int_distribution<int> rowDist(0, std::max(0, src.height - 1));
    std::uniform_int_distribution<int> heightDist(1, std::max(1, src.height / 20));
    std::uniform_int_distribution<int> shiftDist(-params.maxRowShift, params.maxRowShift);

    // 1. Deslocamento horizontal de faixas/linhas
    for (int s = 0; s < params.numSlices; ++s) {
        int yStart = rowDist(rng);
        int sliceHeight = heightDist(rng);
        int dx = shiftDist(rng);

        for (int y = yStart; y < std::min(src.height, yStart + sliceHeight); ++y) {
            for (int x = 0; x < src.width; ++x) {
                temp.pixels[y * src.width + x] = src.at(x - dx, y, params.wrapEdges);
            }
        }
    }

    // 2. Deslocamento independente dos canais R, G e B
    for (int y = 0; y < src.height; ++y) {
        for (int x = 0; x < src.width; ++x) {
            unsigned char r = temp.at(x - params.channelShiftR, y, params.wrapEdges).r;
            unsigned char g = temp.at(x - params.channelShiftG, y, params.wrapEdges).g;
            unsigned char b = temp.at(x - params.channelShiftB, y, params.wrapEdges).b;
            dst.pixels[y * src.width + x] = {r, g, b};
        }
    }

    return dst;
}

int main() {
    std::string inputPath = "input.ppm";
    std::string outputPath = "glitch_output.ppm";

    ImageRGB img;
    if (!loadPPM(inputPath, img)) {
        std::cerr << "Erro ao carregar " << inputPath << " (certifica-te que e um PPM P3/P6 valido).\n";
        return 1;
    }

    GlitchParams params;
    params.seed = 4242;
    params.numSlices = 30;
    params.maxRowShift = 35;
    params.channelShiftR = 14;
    params.channelShiftG = 0;
    params.channelShiftB = -14;
    params.wrapEdges = true;

    ImageRGB glitched = applyGlitch(img, params);

    if (!savePPM(outputPath, glitched)) {
        std::cerr << "Erro ao guardar " << outputPath << "\n";
        return 1;
    }

    std::cout << "Concluido! Guardado em " << outputPath << " (seed=" << params.seed << ")\n";
    return 0;
}
