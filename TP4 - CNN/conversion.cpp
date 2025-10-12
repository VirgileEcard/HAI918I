#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

const int IMG_WIDTH = 32;
const int IMG_HEIGHT = 32;
const int IMG_SIZE = 3072; // 32*32*3
const int NUM_CHANNEL = 3;
const int NUM_TOTAL = 10000;
const int LABEL_SIZE = 1;

const int CLASS_FROG = 6;
const int CLASS_AIRPLANE = 0;

void save_pgm(const std::vector<unsigned char>& gray, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) return;
    file << "P5\n" << IMG_WIDTH << " " << IMG_HEIGHT << "\n255\n";
    file.write(reinterpret_cast<const char*>(gray.data()), gray.size());
}

std::vector<unsigned char> rgb_to_gray(const unsigned char* data) {
    std::vector<unsigned char> gray(IMG_WIDTH * IMG_HEIGHT);
    const unsigned char* red = data;
    const unsigned char* green = data + 1024;
    const unsigned char* blue = data + 2048;

    for (int i = 0; i < IMG_WIDTH * IMG_HEIGHT; ++i) {
        float g = 0.299f * red[i] + 0.587f * green[i] + 0.114f * blue[i];
        gray[i] = static_cast<unsigned char>(std::clamp(g, 0.0f, 255.0f));
    }
    return gray;
}

int main() {
    std::string input_folder = "data"; // dossier où se trouvent les .bin
    std::string output_folder = "C1";
    fs::create_directory(output_folder);

    int count_frog = 0;
    int count_airplane = 0;
    int target_each = 100;

    // Parcourt les fichiers data_batch_1 à data_batch_5
    for (int batch = 1; batch <= 5; ++batch) {
        std::string filename = input_folder + "/data_batch_" + std::to_string(batch) + ".bin";
        std::ifstream file(filename, std::ios::binary);
        if (!file) {
            std::cerr << "Erreur : impossible d'ouvrir " << filename << std::endl;
            continue;
        }

        for (int i = 0; i < NUM_TOTAL; ++i) {
            unsigned char label;
            file.read(reinterpret_cast<char*>(&label), 1);

            unsigned char image[IMG_SIZE];
            file.read(reinterpret_cast<char*>(image), IMG_SIZE);

            if (label == CLASS_FROG && count_frog < target_each) {
                auto gray = rgb_to_gray(image);
                std::string out_name = output_folder + "/cifar10_img_" + std::to_string(count_frog) + ".pgm";
                save_pgm(gray, out_name);
                count_frog++;
            }

            if (label == CLASS_AIRPLANE && count_airplane < target_each) {
                auto gray = rgb_to_gray(image);
                int idx = 100 + count_airplane;
                std::string out_name = output_folder + "/cifar10_img_" + std::to_string(idx) + ".pgm";
                save_pgm(gray, out_name);
                count_airplane++;
            }

            if (count_frog >= target_each && count_airplane >= target_each)
                break;
        }

        if (count_frog >= target_each && count_airplane >= target_each)
            break;
    }

    std::cout << "Conversion terminee" << std::endl;
    std::cout << "  " << count_frog << " images frog sauvegardees (0–99)\n";
    std::cout << "  " << count_airplane << " images airplane sauvegardees (100–199)\n";
    std::cout << "  Dossier : " << output_folder << std::endl;
    return 0;
}
