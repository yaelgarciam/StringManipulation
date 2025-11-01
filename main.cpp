// String manipulation functions
#include <iostream>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <vector>
#include <unordered_set>

// ======= Función para quitar acentos =======
std::string quitarAcentos(const std::string& texto) {
    std::string normalizado;
    normalizado.reserve(texto.size());

    for (size_t i = 0; i < texto.size(); ++i) {
        unsigned char c = texto[i];
        if (c == 0xC3 && i + 1 < texto.size()) {
            unsigned char siguiente = texto[i + 1];
            switch (siguiente) {
                case 0xA1: normalizado += 'a'; break; 
                case 0xA9: normalizado += 'e'; break; 
                case 0xAD: normalizado += 'i'; break; 
                case 0xB3: normalizado += 'o'; break; 
                case 0xBA: normalizado += 'u'; break; 
                case 0xB1: normalizado += 'n'; break; 
                case 0x81: normalizado += 'A'; break; 
                case 0x89: normalizado += 'E'; break; 
                case 0x8D: normalizado += 'I'; break; 
                case 0x93: normalizado += 'O'; break; 
                case 0x9A: normalizado += 'U'; break; 
                case 0x91: normalizado += 'N'; break; 
                default: break;
            }
            i++; // saltar el byte siguiente
        } else {
            normalizado += c;
        }
    }

    return normalizado;
}

// ======= Procesamiento del texto =======
std::vector<std::string> processText(const std::string& file) {
    const size_t BLOQUE_SIZE = 50000;
    std::ifstream infile(file);
    if (!infile.is_open()) {
        std::cerr << "Error opening file: " << file << std::endl;
        return {};
    }

    const std::unordered_set<std::string> stopWords = {
        "a", "an", "the", "and", "or", "but", "is", "are", "was", "were",
        "in", "on", "at", "to", "for", "with", "my", "your", "his", "her",
        "its", "our", "their", "of", "that", "this", "it", "as", "by", 
        "from", ";", ",", ".", "-", "!", "?"
    };

    std::vector<std::string> bloques;
    std::string bloqueActual;
    bloqueActual.reserve(BLOQUE_SIZE);

    std::string line;
    while (std::getline(infile, line)) {
        // Normalizar y limpiar línea
        line = quitarAcentos(line);
        std::transform(line.begin(), line.end(), line.begin(), ::tolower);

        std::istringstream iss(line);
        std::string word;
        while (iss >> word) {
            if (stopWords.find(word) == stopWords.end()) {
                if (bloqueActual.size() + word.size() + 1 > BLOQUE_SIZE) {
                    bloques.push_back(bloqueActual);
                    bloqueActual.clear();
                }
                bloqueActual += word + " ";
            }
        }
    }

    if (!bloqueActual.empty()) {
        bloques.push_back(bloqueActual);
    }

    infile.close();
    return bloques;
}

// ======= Longest Common Substring =======
std::string lcsubstr(const std::string& s1, const std::string& s2) {
    int m = s1.size();
    int n = s2.size();
    std::vector<std::vector<int>> LCSTR(m + 1, std::vector<int>(n + 1, 0));

    int length = 0;
    int end = 0;

    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (s1[i-1] == s2[j-1]) {
                LCSTR[i][j] = LCSTR[i-1][j-1] + 1;
                if (LCSTR[i][j] > length) {
                    length = LCSTR[i][j];
                    end = i - 1;
                }
            } else {
                LCSTR[i][j] = 0;
            }
        }
    }

    return s1.substr(end - length + 1, length);
}

std::string lcsubstrBloques(const std::vector<std::string>& bloques1,
                            const std::vector<std::string>& bloques2) {
    std::string mejorCoincidencia;
    size_t maxLen = 0;

    for (size_t i = 0; i < bloques1.size(); i++) {
        for (size_t j = 0; j < bloques2.size(); j++) {
            std::string actual = lcsubstr(bloques1[i], bloques2[j]);
            if (actual.size() > maxLen) {
                maxLen = actual.size();
                mejorCoincidencia = actual;
            }
        }
    }

    return mejorCoincidencia;
}

// ======= Longest Common Subsequence =======

std::string lcsubseq(const std::string& s1, const std::string& s2) {
    int m = s1.size();
    int n = s2.size();
    std::vector<std::vector<int>> LCS(m + 1, std::vector<int>(n + 1, 0));

    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (s1[i-1] == s2[j-1]) {
                LCS[i][j] = LCS[i-1][j-1] + 1;
            } else {
                LCS[i][j] = std::max(LCS[i-1][j], LCS[i][j-1]);
            }
        }
    }

    std::string result;
    int i = m, j = n;
    while (i > 0 && j > 0) {
        if (s1[i-1] == s2[j-1]) {
            result = s1[i-1] + result;
            i--;
            j--;
        } else if (LCS[i-1][j] > LCS[i][j-1]) {
            i--;
        } else {
            j--;
        }
    }

    return result;
}

std::string lcsubseqBloques(const std::vector<std::string>& bloques1,
                             const std::vector<std::string>& bloques2) {
    std::string mejorCoincidencia;
    size_t maxLen = 0;

    for (size_t i = 0; i < bloques1.size(); i++) {
        for (size_t j = 0; j < bloques2.size(); j++) {
            std::string actual = lcsubseq(bloques1[i], bloques2[j]);
            if (actual.size() > maxLen) {
                maxLen = actual.size();
                mejorCoincidencia = actual;
            }
        }
    }

    return mejorCoincidencia;
}   


int main() {
    std::string Farewell = "FarewellLove.txt"; 
    std::string Desire = "TheDesireOfLife.txt";

    std::vector<std::string> bloques1 = processText(Farewell);
    std::vector<std::string> bloques2 = processText(Desire);

    std::cout << "Bloques en libro 1: " << bloques1.size() << std::endl;
    std::cout << "Bloques en libro 2: " << bloques2.size() << std::endl;

    std::string resultado = lcsubstrBloques(bloques1, bloques2);

    std::cout << "\nCoincidencia más larga encontrada:\n" << resultado << std::endl;
    std::cout << "Longitud: " << resultado.size() << std::endl;

    std::string resultadoLCS = lcsubseqBloques(bloques1, bloques2);
    std::cout << "\nSubsecuencia común más larga encontrada:\n" << resultadoLCS << std::endl;
    std::cout << "Longitud: " << resultadoLCS.size() << std::endl;

    return 0;
}
