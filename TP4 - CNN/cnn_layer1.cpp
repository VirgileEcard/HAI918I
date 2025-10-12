#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <random>
#include <algorithm>

namespace fs = std::filesystem;

const int WIDTH = 32;
const int HEIGHT = 32;
const int FILTER_SIZE = 3;
const int CONV_OUTPUT = WIDTH - FILTER_SIZE + 1; // 30
const int POOL_SIZE = 2;
const int POOL_OUTPUT = CONV_OUTPUT / POOL_SIZE; // 15
const int NUM_FILTERS = 5;

// --- Lecture d'une image PGM ---
bool read_pgm(const std::string& filename, std::vector<float>& image) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) return false;

    std::string magic;
    file >> magic;
    if (magic != "P5") {
        std::cerr << "Erreur : " << filename << " n'est pas un P5 PGM.\n";
        return false;
    }

    int w, h, maxval;
    file >> w >> h >> maxval;
    file.ignore(1);

    if (w != WIDTH || h != HEIGHT) {
        std::cerr << "Erreur : " << filename << " a une taille inattendue.\n";
        return false;
    }

    std::vector<unsigned char> buffer(w * h);
    file.read(reinterpret_cast<char*>(buffer.data()), w * h);

    image.resize(w * h);
    for (int i = 0; i < w * h; ++i)
        image[i] = buffer[i] / 255.0f;

    return true;
}

// --- Sauvegarde PGM ---
void save_pgm(const std::vector<float>& data, int width, int height, const std::string& filename) {
    // Normaliser les valeurs entre 0 et 255
    float min_val = *std::min_element(data.begin(), data.end());
    float max_val = *std::max_element(data.begin(), data.end());
    float range = max_val - min_val;
    if (range == 0) range = 1.0f;

    std::vector<unsigned char> buffer(data.size());
    for (size_t i = 0; i < data.size(); ++i) {
        float norm = (data[i] - min_val) / range;
        buffer[i] = static_cast<unsigned char>(norm * 255);
    }

    std::ofstream pgm(filename, std::ios::binary);
    pgm << "P5\n" << width << " " << height << "\n255\n";
    pgm.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}

// --- Appliquer une convolution 3x3 ---
std::vector<float> apply_convolution(const std::vector<float>& image, const std::vector<std::vector<float>>& kernel) {
    std::vector<float> output(CONV_OUTPUT * CONV_OUTPUT, 0.0f);

    for (int y = 1; y < HEIGHT - 1; ++y) {
        for (int x = 1; x < WIDTH - 1; ++x) {
            float sum = 0.0f;
            for (int ky = -1; ky <= 1; ++ky)
                for (int kx = -1; kx <= 1; ++kx)
                    sum += image[(y + ky) * WIDTH + (x + kx)] * kernel[ky + 1][kx + 1];
            output[(y - 1) * CONV_OUTPUT + (x - 1)] = sum;
        }
    }

    return output;
}

// --- ReLU ---
void apply_relu(std::vector<float>& data) {
    for (auto& v : data)
        v = std::max(0.0f, v);
}

// --- Max pooling 2x2 ---
std::vector<float> max_pooling(const std::vector<float>& input) {
    std::vector<float> output(POOL_OUTPUT * POOL_OUTPUT, 0.0f);
    for (int y = 0; y < POOL_OUTPUT; ++y) {
        for (int x = 0; x < POOL_OUTPUT; ++x) {
            float max_val = -1e9;
            for (int dy = 0; dy < POOL_SIZE; ++dy)
                for (int dx = 0; dx < POOL_SIZE; ++dx) {
                    int in_y = y * POOL_SIZE + dy;
                    int in_x = x * POOL_SIZE + dx;
                    max_val = std::max(max_val, input[in_y * CONV_OUTPUT + in_x]);
                }
            output[y * POOL_OUTPUT + x] = max_val;
        }
    }
    return output;
}

// --- Création des filtres ---
std::vector<std::vector<std::vector<float>>> create_filters() {
    std::vector<std::vector<std::vector<float>>> filters(NUM_FILTERS, std::vector<std::vector<float>>(3, std::vector<float>(3)));

    // Passe-haut 1 : Laplacien
    filters[0] = {
        { -1, -1, -1 },
        { -1,  8, -1 },
        { -1, -1, -1 }
    };

    // Passe-haut 2 : Sobel vertical
    filters[1] = {
        { -1, 0, 1 },
        { -2, 0, 2 },
        { -1, 0, 1 }
    };

    // Passe-bas 1 : flou moyen
    filters[2] = {
        { 1/9.0f, 1/9.0f, 1/9.0f },
        { 1/9.0f, 1/9.0f, 1/9.0f },
        { 1/9.0f, 1/9.0f, 1/9.0f }
    };

    // Passe-bas 2 : gaussien léger
    filters[3] = {
        { 1/16.0f, 2/16.0f, 1/16.0f },
        { 2/16.0f, 4/16.0f, 2/16.0f },
        { 1/16.0f, 2/16.0f, 1/16.0f }
    };

    // Aléatoire
    std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
            filters[4][y][x] = dist(gen);

    return filters;
}

int main() {
    std::string folder = "C1";
    std::string out_folder = "features";
    fs::create_directory(out_folder);

    auto filters = create_filters();
    int num_processed = 0;

    for (int i = 0; i < 200; ++i) {
        std::string filename = folder + "/cifar10_img_" + std::to_string(i) + ".pgm";
        std::vector<float> image;

        if (!read_pgm(filename, image)) {
            std::cerr << "Impossible de lire " << filename << std::endl;
            continue;
        }

        for (int f = 0; f < NUM_FILTERS; ++f) {
            // 1️⃣ Convolution
            auto conv = apply_convolution(image, filters[f]);
            // 2️⃣ ReLU
            apply_relu(conv);
            // 3️⃣ Pooling
            auto pooled = max_pooling(conv);

            // 4️⃣ Sauvegarde
            std::string out_name = out_folder + "/img_" + std::to_string(i) + "_f" + std::to_string(f) + ".pgm";
            save_pgm(pooled, POOL_OUTPUT, POOL_OUTPUT, out_name);
        }

        ++num_processed;
    }

    std::cout << "Couche 1 CNN terminee : " << img_processed << " images traitees." << std::endl;
    std::cout << "feature maps sauvegardees dans le dossier 'features/'.\n";
    return 0;
}
