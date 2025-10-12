#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>
#include <numeric>

namespace fs = std::filesystem;

const int WIDTH = 27;
const int HEIGHT = 20;
const int SIZE = WIDTH * HEIGHT;

// --- Lecture d'une image PGM ---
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

// --- Sauvegarde PGM ---
void save_pgm(const std::vector<float>& data, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) return;

    file << "P5\n" << WIDTH << " " << HEIGHT << "\n255\n";
    for (float v : data) {
        unsigned char val = static_cast<unsigned char>(std::clamp(v * 255.0f, 0.0f, 255.0f));
        file.write(reinterpret_cast<const char*>(&val), 1);
    }
}

int main() {
    std::string in_folder = "flat_features";
    std::string out_file = "average_flattened.pgm";

    int num_images = 180; // premières images
    std::vector<float> avg(SIZE, 0.0f);

    int count = 0;
    for (int i = 100; i < num_images; ++i) {
        std::string filename = in_folder + "/flattened_" + std::to_string(i) + ".pgm";
        std::vector<float> img;
        if (!read_pgm(filename, img)) {
            std::cerr << "Impossible de lire " << filename << std::endl;
            continue;
        }
        if (img.size() != SIZE) {
            std::cerr << "Taille inattendue dans " << filename << std::endl;
            continue;
        }
        for (int j = 0; j < SIZE; ++j)
            avg[j] += img[j];
        count++;
    }

    if (count == 0) {
        std::cerr << "Aucune image valide trouvee." << std::endl;
        return 1;
    }

    // Moyenne
    for (float &v : avg) v /= count;

    // Normalisation pour visualisation
    float minv = *std::min_element(avg.begin(), avg.end());
    float maxv = *std::max_element(avg.begin(), avg.end());
    for (float &v : avg)
        v = (maxv > minv) ? (v - minv) / (maxv - minv) : 0.0f;

    save_pgm(avg, out_file);

    std::cout << "Moyenne calculee sur " << count << " images.\n";
    std::cout << "Fichier sauvegarde : " << out_file << std::endl;

    return 0;
}
