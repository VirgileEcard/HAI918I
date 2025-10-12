#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

const int FEATURES_PER_IMG = 15;
const int FEATURE_WIDTH = 6;
const int FEATURE_HEIGHT = 6;
const int FEATURE_SIZE = FEATURE_WIDTH * FEATURE_HEIGHT; // 36
const int FLATTENED_SIZE = FEATURES_PER_IMG * FEATURE_SIZE; // 540
const int OUT_W = 27;  // 27 × 20 = 540
const int OUT_H = 20;

// --- Lecture d'une image PGM (6x6) ---
bool read_pgm(const std::string& filename, std::vector<float>& img) {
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

    img.resize(w * h);
    for (int i = 0; i < w * h; ++i)
        img[i] = buffer[i] / 255.0f;

    return true;
}

// --- Sauvegarde en PGM ---
void save_pgm(const std::vector<float>& data, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) return;

    file << "P5\n" << OUT_W << " " << OUT_H << "\n255\n";

    for (float v : data) {
        unsigned char val = static_cast<unsigned char>(std::clamp(v * 255.0f, 0.0f, 255.0f));
        file.write(reinterpret_cast<const char*>(&val), 1);
    }
}

int main() {
    std::string in_folder = "features2";   // dossier d'entrée
    std::string out_folder = "flat_features"; // dossier de sortie
    fs::create_directory(out_folder);

    int num_images = 200; // 100 frog + 100 airplane
    int num_featuremaps = 5;
    int num_filters_layer2 = 3; // total 15 features

    for (int img = 0; img < num_images; ++img) {
        std::vector<float> flat;
        flat.reserve(FLATTENED_SIZE);

        // Lire les 15 features de cette image
        for (int fm = 0; fm < num_featuremaps; ++fm) {
            for (int f = 0; f < num_filters_layer2; ++f) {
                std::string filename = in_folder + "/img_" + std::to_string(img)
                                     + "_f" + std::to_string(fm)
                                     + "_l2f" + std::to_string(f) + ".pgm";
                std::vector<float> feature;
                if (!read_pgm(filename, feature)) {
                    std::cerr << "Impossible de lire " << filename << std::endl;
                    continue;
                }
                flat.insert(flat.end(), feature.begin(), feature.end());
            }
        }

        if (flat.size() != FLATTENED_SIZE) {
            std::cerr << "Taille inattendue pour l’image " << img << " (" << flat.size() << " valeurs)\n";
            continue;
        }

        // Normalisation min-max pour la visualisation
        float minv = *std::min_element(flat.begin(), flat.end());
        float maxv = *std::max_element(flat.begin(), flat.end());
        for (auto &v : flat) v = (maxv > minv) ? (v - minv) / (maxv - minv) : 0.0f;

        save_pgm(flat, out_folder + "/flattened_" + std::to_string(img) + ".pgm");
    }

    std::cout << "Conversion terminee : 200 imagettes 27x20 sauvegardees dans " << out_folder << std::endl;
    return 0;
}
