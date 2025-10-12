#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <random>
#include <algorithm>

namespace fs = std::filesystem;

const int INPUT_SIZE = 15;          // Entrée : 15x15
const int FILTER_SIZE = 3;
const int CONV_OUTPUT = INPUT_SIZE - FILTER_SIZE + 1; // 13x13
const int POOL_SIZE = 2;
const int POOL_OUTPUT = CONV_OUTPUT / POOL_SIZE;      // 6x6
const int NUM_FILTERS = 3; // passe-haut, passe-bas, aléatoire

// --- Lecture d'une image PGM (15x15) ---
bool read_pgm(const std::string& filename, std::vector<float>& image) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) return false;

    std::string magic;
    file >> magic;
    if (magic != "P5") return false;

    int w, h, maxval;
    file >> w >> h >> maxval;
    file.ignore(1);

    std::vector<unsigned char> buffer(w * h);
    file.read(reinterpret_cast<char*>(buffer.data()), w * h);

    image.resize(w * h);
    for (int i = 0; i < w * h; ++i)
        image[i] = buffer[i] / 255.0f;

    return true;
}

// --- Sauvegarde PGM ---
void save_pgm(const std::vector<float>& data, int width, int height, const std::string& filename) {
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

// --- Convolution 3x3 ---
std::vector<float> apply_convolution(const std::vector<float>& image, const std::vector<std::vector<float>>& kernel) {
    std::vector<float> output(CONV_OUTPUT * CONV_OUTPUT, 0.0f);

    for (int y = 1; y < INPUT_SIZE - 1; ++y) {
        for (int x = 1; x < INPUT_SIZE - 1; ++x) {
            float sum = 0.0f;
            for (int ky = -1; ky <= 1; ++ky)
                for (int kx = -1; kx <= 1; ++kx)
                    sum += image[(y + ky) * INPUT_SIZE + (x + kx)] * kernel[ky + 1][kx + 1];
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

// --- Max Pooling 2x2 ---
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

// --- Création des 3 filtres ---
std::vector<std::vector<std::vector<float>>> create_filters() {
    std::vector<std::vector<std::vector<float>>> filters(NUM_FILTERS, std::vector<std::vector<float>>(3, std::vector<float>(3)));

    // Passe-haut : Laplacien
    filters[0] = {
        { -1, -1, -1 },
        { -1,  8, -1 },
        { -1, -1, -1 }
    };

    // Passe-bas : flou
    filters[1] = {
        { 1/9.0f, 1/9.0f, 1/9.0f },
        { 1/9.0f, 1/9.0f, 1/9.0f },
        { 1/9.0f, 1/9.0f, 1/9.0f }
    };

    // Aléatoire
    std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
            filters[2][y][x] = dist(gen);

    return filters;
}

int main() {
    std::string in_folder = "features";
    std::string out_folder = "features2";
    fs::create_directory(out_folder);

    auto filters = create_filters();

    int num_images = 200;  // 100 images
    int num_featuremaps = 5; // 5 feature maps par image (de layer1)
    int img_processed = 0;

    for (int img = 0; img < num_images; ++img) {
        for (int fm = 0; fm < num_featuremaps; ++fm) {
            // Lire l'image d'entrée
            std::string filename = in_folder + "/img_" + std::to_string(img) + "_f" + std::to_string(fm) + ".pgm";
            std::vector<float> input;

            if (!read_pgm(filename, input)) {
                std::cerr << "Impossible de lire " << filename << std::endl;
                continue;
            }

            // Appliquer les 3 filtres
            for (int f = 0; f < NUM_FILTERS; ++f) {
                auto conv = apply_convolution(input, filters[f]);
                apply_relu(conv);
                auto pooled = max_pooling(conv);

                std::string out_name = out_folder + "/img_" + std::to_string(img)
                                      + "_f" + std::to_string(fm)
                                      + "_l2f" + std::to_string(f) + ".pgm";
                save_pgm(pooled, POOL_OUTPUT, POOL_OUTPUT, out_name);
            }
        }
        ++img_processed;
    }

    std::cout << "Couche 2 CNN terminee : " << img_processed << " images traitees." << std::endl;
    std::cout << "feature maps sauvegardees dans le dossier 'features2/'.\n";
    return 0;
}
