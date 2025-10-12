#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <random>
#include <cmath>
#include <algorithm>

namespace fs = std::filesystem;

const int NUM_INPUTS = 15 * 6 * 6; // 540
const int NUM_CLASSES = 2;

// --- Lecture d'une image PGM ---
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

// --- Softmax ---
std::vector<float> softmax(const std::vector<float>& input) {
    std::vector<float> expv(input.size());
    float max_val = *std::max_element(input.begin(), input.end());

    float sum = 0.0f;
    for (size_t i = 0; i < input.size(); ++i) {
        expv[i] = std::exp(input[i] - max_val);
        sum += expv[i];
    }

    for (float& v : expv) v /= sum;
    return expv;
}

// --- Génération aléatoire des poids et biais ---
void init_weights(std::vector<std::vector<float>>& W, std::vector<float>& b) {
    std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-0.05f, 0.05f);

    for (int i = 0; i < NUM_INPUTS; ++i)
        for (int j = 0; j < NUM_CLASSES; ++j)
            W[i][j] = dist(gen);

    for (int j = 0; j < NUM_CLASSES; ++j)
        b[j] = dist(gen);
}

// --- Couche fully connected ---
std::vector<float> dense_layer(const std::vector<float>& x,
                               const std::vector<std::vector<float>>& W,
                               const std::vector<float>& b) {
    std::vector<float> y(NUM_CLASSES, 0.0f);
    for (int j = 0; j < NUM_CLASSES; ++j) {
        float sum = b[j];
        for (int i = 0; i < NUM_INPUTS; ++i)
            sum += x[i] * W[i][j];
        y[j] = sum;
    }
    return y;
}

// --- Calcul F1 ---
void compute_f1(int TP, int FP, int TN, int FN) {
    float precision = TP + FP == 0 ? 0 : (float)TP / (TP + FP);
    float recall = TP + FN == 0 ? 0 : (float)TP / (TP + FN);
    float f1 = (precision + recall == 0) ? 0 : (2 * precision * recall) / (precision + recall);

    std::cout << "\nEvaluation du modele\n";
    std::cout << "----------------------------\n";
    std::cout << "TP = " << TP << "   FP = " << FP << "\n";
    std::cout << "FN = " << FN << "   TN = " << TN << "\n\n";
    std::cout << "Precision = " << precision << "\n";
    std::cout << "Recall    = " << recall << "\n";
    std::cout << "F1-Score  = " << f1 << "\n";
}

int main() {
    std::string in_folder = "features2";
    std::string out_folder = "predictions";
    fs::create_directory(out_folder);

    // Initialisation aléatoire des poids
    std::vector<std::vector<float>> W(NUM_INPUTS, std::vector<float>(NUM_CLASSES));
    std::vector<float> b(NUM_CLASSES);
    init_weights(W, b);

    int num_images = 200;
    int num_featuremaps = 5; // de layer1
    int num_filters_layer2 = 3; // de layer2

    int TP = 0, FP = 0, TN = 0, FN = 0;


    for (int img = 0; img < num_images; ++img) {
        std::vector<float> input_flat;
        input_flat.reserve(NUM_INPUTS);

        // Lire les 15 feature maps 6x6 (5*3)
        for (int fm = 0; fm < num_featuremaps; ++fm) {
            for (int f = 0; f < num_filters_layer2; ++f) {
                std::string filename = in_folder + "/img_" + std::to_string(img)
                                     + "_f" + std::to_string(fm)
                                     + "_l2f" + std::to_string(f) + ".pgm";
                std::vector<float> feature;
                if (!read_pgm(filename, feature)) {
                    std::cerr << "Erreur lecture : " << filename << std::endl;
                    continue;
                }
                input_flat.insert(input_flat.end(), feature.begin(), feature.end());
            }
        }

        if (input_flat.size() != NUM_INPUTS) {
            std::cerr << "Image " << img << ": taille inattendue (" << input_flat.size() << ")\n";
            continue;
        }

        float mean = std::accumulate(input_flat.begin(), input_flat.end(), 0.0f) / input_flat.size();
        for (auto &v : input_flat) v -= mean;

        // Calcul Dense + Softmax
        auto logits = dense_layer(input_flat, W, b);
        auto probs = softmax(logits);

        // Sauvegarde des probabilités
        std::string out_name = out_folder + "/img_" + std::to_string(img) + "_probs.txt";
        std::ofstream out(out_name);
        out << "Image " << img << " - Probabilites par classe:\n";
        for (int j = 0; j < NUM_CLASSES; ++j)
            out << "Classe " << j << " : " << probs[j] << "\n";

        // Classe prédite
        int pred = std::max_element(probs.begin(), probs.end()) - probs.begin();
        out << "\nClasse predite : " << pred << "\n";

        std::cout << "Image " << img << " -> classe " << pred << std::endl;

                // Vérité terrain : 0–99 = frog (classe 1), 100–199 = airplane (classe 0)
        int true_label = (img < 100) ? 1 : 0;

        if (pred == 1 && true_label == 1) TP++;
        else if (pred == 1 && true_label == 0) FP++;
        else if (pred == 0 && true_label == 0) TN++;
        else if (pred == 0 && true_label == 1) FN++;
    }

    std::cout << "\nPredictions sauvegardees dans 'predictions/'.\n";

    compute_f1(TP, FP, TN, FN);
    
    return 0;
}
