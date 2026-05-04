#include "Parser.h"
#include <fstream>
#include <iostream>

using namespace std;

// ────────────────────────────────────────────────────────────────────────────
// Public entry point
// ────────────────────────────────────────────────────────────────────────────

/**
 * @brief Parses both input files and returns an aggregated ParseResult.
 * @complexity O(L * P) – L lines in ranges file, P points per line.
 */
ParseResult Parser::parse(const string& rangesFile,
                          const string& configFile) const {
    
    ParseResult res;
    parseRangesFile(rangesFile, res);
    if (res.success)
        parseConfigFile(configFile, res);
    return res;
}

void Parser::parseRangesFile(const string& filename, ParseResult& res) const {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Erro: Nao foi possivel abrir '" << filename << "'!\n";
        res.success = false;
        return;
    }

    string line;
    while (getline(file, line)) {
        line = stripComment(line);
        line = trim(line);
        if (line.empty()) continue;
        parseRangeLine(line, res);
    }
}

void Parser::parseConfigFile(const string& filename, ParseResult& res) const {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Erro: Nao foi possivel abrir '" << filename << "'!\n";
        res.success = false;
        return;
    }

    string line;
    while (getline(file, line)) {
        line = stripComment(line);
        line = trim(line);
        if (line.empty()) continue;
        parseConfigLine(line, res);
    }
}

// ────────────────────────────────────────────────────────────────────────────
// Line-level parsers
// ────────────────────────────────────────────────────────────────────────────

/**
 * @brief Parses one live-range line of the form  "varName: p1+,p2,p3-"
 *
 * Each token after the colon becomes a ProgramPoint:
 *   - trailing '+' → definition (isDef())
 *   - trailing '-' → last use   (isLastUse())
 *   - no suffix    → intermediate point
 *
 * @complexity O(P) where P = number of comma-separated tokens.
 */
void Parser::parseRangeLine(const string& line, ParseResult& res) const {
    size_t colon = line.find(':');
    if (colon == string::npos) {
        cerr << "Linha sem ':' ignorada: " << line << "\n";
        return;
    }

    LiveRange lr;
    lr.variable = trim(line.substr(0, colon));

    if (lr.variable.empty()) {
        cerr << "Nome de variavel vazio. Linha ignorada.\n";
        return;
    }

    string pointsStr = trim(line.substr(colon + 1));
    vector<string> tokens = splitBy(pointsStr, ',');

    for (const string& raw : tokens) {
        string tok = trim(raw);
        if (tok.empty()) continue;

        ProgramPoint pp;
        char suffix = tok.back();

        if (suffix == '+' || suffix == '-') {
            pp.marker = suffix;
            tok = tok.substr(0, tok.size() - 1);
        } else {
            pp.marker = '\0';
        }

        pp.line = toInt(tok);
        if (pp.line <= 0) {
            cerr << "Numero de linha invalido '" << tok << "' em '"
                 << lr.variable << "'. Ignorado.\n";
            continue;
        }

        lr.points.push_back(pp);
    }

    if (lr.points.empty()) {
        cerr << "Live range vazio para '" << lr.variable << "'. Ignorado.\n";
        return;
    }

    res.liveRanges.push_back(lr);
}

/**
 * @brief Parses one config line of the form  "key: value"
 *
 * Recognised keys:
 *   - "registers"  → integer ≥ 1
 *   - "algorithm"  → basic | spilling,K | splitting,K | free
 *
 * @complexity O(1).
 */
void Parser::parseConfigLine(const string& line, ParseResult& res) const {
    size_t colon = line.find(':');
    if (colon == string::npos) {
        cerr << "Linha de config sem ':' : " << line << "\n";
        return;
    }

    string key   = trim(line.substr(0, colon));
    string value = trim(line.substr(colon + 1));

    if (key == "registers") {
        int n = toInt(value);
        if (n <= 0) {
            cerr << "Erro: 'registers' deve ser > 0. Recebido: " << value << "\n";
            res.success = false;
        } else {
            res.config.registers = n;
        }
    }
    else if (key == "algorithm") {
        vector<string> parts = splitBy(value, ',');
        string modeName = trim(parts[0]);

        if      (modeName == "basic")    res.config.algorithm = AlgorithmType::BASIC;
        else if (modeName == "spilling") res.config.algorithm = AlgorithmType::SPILLING;
        else if (modeName == "splitting")res.config.algorithm = AlgorithmType::SPLITTING;
        else if (modeName == "free")     res.config.algorithm = AlgorithmType::FREE;
        else {
            cerr << "Algoritmo desconhecido: '" << modeName << "'. Usado 'basic'.\n";
            res.config.algorithm = AlgorithmType::BASIC;
        }

        if (parts.size() >= 2)
            res.config.algorithmParam = toInt(trim(parts[1]));
    }
    else {
        cerr << "Chave desconhecida ignorada: " << key << "\n";
    }
}

// ────────────────────────────────────────────────────────────────────────────
// Utility helpers
// ────────────────────────────────────────────────────────────────────────────

string Parser::stripComment(const string& line) const {
    size_t pos = line.find('#');
    return (pos == string::npos) ? line : line.substr(0, pos);
}

string Parser::trim(const string& s) const {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end   = s.find_last_not_of (" \t\r\n");
    if (start == string::npos) return "";
    string result = s.substr(start, end - start + 1);
    // strip surrounding quotes if present
    if (result.size() >= 2 && result.front() == '"' && result.back() == '"')
        result = result.substr(1, result.size() - 2);
    return result;
}

vector<string> Parser::splitBy(const string& s, char sep) const {
    vector<string> parts;
    string current;
    for (char c : s) {
        if (c == sep) { parts.push_back(current); current.clear(); }
        else          { current += c; }
    }
    parts.push_back(current);
    return parts;
}

int Parser::toInt(const string& s) const {
    try {
        return stoi(s);
    } catch (...) {
        cerr << "Erro: Falha ao converter '" << s << "' para numero. Assumido 0.\n";
        return 0;
    }
}
