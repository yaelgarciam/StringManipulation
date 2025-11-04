// String manipulation functions - Project 1
// comando para compilar: clang++ -O3 -std=c++17 -march=native project1.cpp -o p && ./p
#include <iostream>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <vector>
#include <unordered_set>
#include <chrono>

#include <iostream>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <vector>
#include <unordered_set>
#include <chrono>
#include <cctype>

//Jaccard (texto completo) 

//Texto completo (sin filtrar stopwords) 
static std::string processTextWhole(const std::string& file) {
    std::ifstream infile(file);
    if (!infile.is_open()) {
        std::cerr << "Error opening file: " << file << std::endl;
        return {};
    }
    std::string all, line;
    while (std::getline(infile, line)) {
        extern std::string quitarAcentos(const std::string& texto);
        line = quitarAcentos(line);
        std::transform(line.begin(), line.end(), line.begin(), ::tolower);
        all += line;
        all.push_back(' ');
    }
    return all;
}

//N-gramas + Jaccard sobre palabras

static std::vector<std::string> splitWords(const std::string& s) {
    std::vector<std::string> out;
    out.reserve(s.size() / 6);
    std::string cur;
    cur.reserve(32);
    for (unsigned char c : s) {
        if (std::isalnum(c)) {
            cur.push_back((char)std::tolower(c));
        } else {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static std::unordered_set<std::string> buildShingles(const std::string& block, int k) {
    std::unordered_set<std::string> S;
    auto words = splitWords(block);
    if ((int)words.size() < k) return S;
    const std::string SEP = "\x1F";
    std::string window;
    for (int i = 0; i < k; ++i) {
        if (i) window += SEP;
        window += words[i];
    }
    S.insert(window);
    for (size_t i = k; i < words.size(); ++i) {
        window.clear();
        for (int t = (int)i - k + 1; t <= (int)i; ++t) {
            if (t != (int)i - k + 1) window += SEP;
            window += words[t];
        }
        S.insert(window);
    }
    return S;
}

static double jaccardSets(const std::unordered_set<std::string>& A,
                          const std::unordered_set<std::string>& B) {
    if (A.empty() && B.empty()) return 1.0;
    size_t inter = 0;
    const auto *X = &A, *Y = &B;
    if (B.size() < A.size()) { X = &B; Y = &A; }
    for (const auto& s : *X) inter += Y->count(s);
    const size_t uni = A.size() + B.size() - inter;
    return uni ? (double)inter / (double)uni : 0.0;
}

struct JaccardReport {
    double mejor = 0.0;
    double promedio = 0.0;
    std::string ejemploComun; 
};

static JaccardReport jaccardBloquesNgramas(const std::vector<std::string>& bloques1,
                                           const std::vector<std::string>& bloques2,
                                           int k) {
    double suma = 0.0;
    int cnt = 0;
    double best = 0.0;
    std::string ejemplo;

    for (size_t i = 0; i < bloques1.size(); ++i) {
        auto S1 = buildShingles(bloques1[i], k);
        for (size_t j = 0; j < bloques2.size(); ++j) {
            auto S2 = buildShingles(bloques2[j], k);
            double sim = jaccardSets(S1, S2);
            suma += sim; cnt++;

            if (sim > best) {
                best = sim;
                for (const auto& s : S1) { if (S2.count(s)) { ejemplo = s; break; } }
            }
        }
    }
    JaccardReport r;
    r.mejor = best;
    r.promedio = (cnt ? suma / cnt : 0.0);
    r.ejemploComun = ejemplo;
    return r;
}

//Utilidades comunes (preprocesamiento, bloques)

std::string obtenerBloqueExtendido(const std::vector<std::string>& bloques, int i, int k) {
    std::string resultado = bloques[i];
    if (i > 0)
        resultado = bloques[i - 1].substr(bloques[i - 1].size() - std::min((size_t)k, bloques[i - 1].size())) + resultado;
    if (i < (int)bloques.size() - 1)
        resultado += bloques[i + 1].substr(0, std::min((size_t)k, bloques[i + 1].size()));
    return resultado;
}

//Procesamiento del texto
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
            i++;
        } else {
            normalizado += c;
        }
    }

    return normalizado;
}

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

//Algoritmos: LCSubstr, LCS, Levenshtein

//Longest Common Substring
std::string lcsubstr(const std::string& s1, const std::string& s2) {
    int m = (int)s1.size();
    int n = (int)s2.size();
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

//Longest Common Subsequence
std::string lcsubseq(const std::string& s1, const std::string& s2) {
    int m = (int)s1.size();
    int n = (int)s2.size();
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

//Levenshtein Distance
int levenshtein(const std::string& s1, const std::string& s2) {
    int n = (int)s1.size();
    int m = (int)s2.size();

    std::vector<int> prev(m + 1), curr(m + 1);

    for (int j = 0; j <= m; j++) prev[j] = j;

    for (int i = 1; i <= n; i++) {
        curr[0] = i;
        for (int j = 1; j <= m; j++) {
            int costo = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            curr[j] = std::min({
                prev[j] + 1,        
                curr[j - 1] + 1,    
                prev[j - 1] + costo 
            });
        }
        std::swap(prev, curr);
    }

    return prev[m];
}

std::pair<double, int> levenshteinBloques(const std::vector<std::string>& bloques1,
                                          const std::vector<std::string>& bloques2) {
    double similitudTotal = 0.0;
    long long distanciaTotal = 0;
    int totalComparaciones = 0;
    int solapamiento = 10000;

    for (size_t i = 0; i < bloques1.size(); i++) {
        std::string bloqueExt1 = obtenerBloqueExtendido(bloques1, i, solapamiento);
        for (size_t j = 0; j < bloques2.size(); j++) {
            std::string bloqueExt2 = obtenerBloqueExtendido(bloques2, j, solapamiento);

            int distancia = levenshtein(bloqueExt1, bloqueExt2);
            int maxLen = (int)std::max(bloqueExt1.size(), bloqueExt2.size());

            if (maxLen > 0) {
                double sim = (1.0 - (double)distancia / maxLen) * 100.0;
                similitudTotal += sim;
                distanciaTotal += distancia;
                totalComparaciones++;
            }
        }
    }

    double promedioSimilitud = (totalComparaciones > 0) ? similitudTotal / totalComparaciones : 0.0;
    int promedioDistancia = (totalComparaciones > 0) ? (int)(distanciaTotal / totalComparaciones) : 0;

    return std::pair<double, int>(promedioSimilitud, promedioDistancia);
}

//Jaccard (texto completo)
static JaccardReport jaccardTextoCompleto_words(const std::string& t1,
                                                const std::string& t2,
                                                int k) {
    auto S1 = buildShingles(t1, k);
    auto S2 = buildShingles(t2, k);
    JaccardReport r;
    r.promedio = r.mejor = jaccardSets(S1, S2);
    for (const auto& s : S1) { if (S2.count(s)) { r.ejemploComun = s; break; } }
    return r;
}

int main(int argc, char** argv) {
    std::string Farewell = "FarewellLove.txt";
    std::string Desire   = "TheDesireOfLife.txt";

    bool fast = (argc > 1 && std::string(argv[1]) == "fast");
    size_t MAX_BLOCKS_FAST = 2;  

    std::vector<std::string> bloques1 = processText(Farewell);
    std::vector<std::string> bloques2 = processText(Desire);

    if (fast) {
        if (bloques1.size() > MAX_BLOCKS_FAST) bloques1.resize(MAX_BLOCKS_FAST);
        if (bloques2.size() > MAX_BLOCKS_FAST) bloques2.resize(MAX_BLOCKS_FAST);
        std::cerr << "[FAST] Bloques usados: " << bloques1.size() << " vs " << bloques2.size() << "\n";
    }

    int sizeFarewell = 0, sizeDesire = 0;
    for (const auto& b : bloques1) sizeFarewell += (int)b.size();
    for (const auto& b : bloques2) sizeDesire  += (int)b.size();

    if (!fast) {
        //Longest Common Substring 
        auto start1 = std::chrono::high_resolution_clock::now();
        std::string resultado = lcsubstrBloques(bloques1, bloques2);
        auto end1 = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed1 = end1 - start1;

        std::cout << "\nLCSubstr encontrado:\n" << resultado << std::endl;
        std::cout << "Longitud: " << resultado.size() << std::endl;
        std::cout << "Porcentaje de similitud: "
                  << (static_cast<double>(resultado.size()) / std::min(sizeFarewell, sizeDesire) * 100)
                  << "%" << std::endl;
        std::cout << "Tiempo de ejecución: " << elapsed1.count() << " segundos" << std::endl;

        //Longest Common Subsequence
        auto start2 = std::chrono::high_resolution_clock::now();
        std::string resultadoLCS = lcsubseqBloques(bloques1, bloques2);
        auto end2 = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed2 = end2 - start2;

        std::cout << "\nLCSubseq encontrada:\n" << resultadoLCS.substr(0, 100) << "..." << std::endl;
        std::cout << "Longitud: " << resultadoLCS.size() << std::endl;
        std::cout << "Porcentaje de similitud: "
                  << (static_cast<double>(resultadoLCS.size()) / std::min(sizeFarewell, sizeDesire) * 100)
                  << "%" << std::endl;
        std::cout << "Tiempo de ejecución: " << elapsed2.count() << " segundos" << std::endl;

        //Distancia de Levenshtein
        auto start3 = std::chrono::high_resolution_clock::now();
        auto [porcentaje, distancia] = levenshteinBloques(bloques1, bloques2);
        auto end3 = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed3 = end3 - start3;

        std::cout << "\nDistancia de Levenshtein: " << distancia << std::endl;
        std::cout << "Porcentaje de similitud: " << porcentaje << "%" << std::endl;
        std::cout << "Tiempo de ejecución: " << elapsed3.count() << " segundos" << std::endl;
    } else {
        std::cerr << "[FAST] Saltando LCSubstr, LCS y Levenshtein...\n";
    }

    //Jaccard n-gramas sobre texto completo 
    auto start4 = std::chrono::high_resolution_clock::now();
    int K = 3;
    std::string whole1 = processTextWhole(Farewell);
    std::string whole2 = processTextWhole(Desire);
    JaccardReport jr = jaccardTextoCompleto_words(whole1, whole2, K);
    auto end4 = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed4 = end4 - start4;

    std::cout << "\nJaccard por " << K << "-gramas (palabras) [texto completo]" << std::endl;
    std::cout << "Similitud global: " << (jr.mejor * 100.0) << "%\n";
    if (!jr.ejemploComun.empty()) {
        for (char& c : jr.ejemploComun) if (c == '\x1F') c = ' ';
        std::cout << "Ejemplo de shingle comun: \"" << jr.ejemploComun << "\"\n";
    }
    std::cout << "Tiempo de ejecucion: " << elapsed4.count() << " segundos\n";

    if (fast) std::cerr << "[FAST] Terminado.\n";
    return 0;
}
