#include "Parser.h"
#include <fstream>
#include <iostream>

using namespace std;


/**
 * @brief Parses input files into a ParseResult.
 * 
 * Processes both the live ranges and the configuration file.
 * 
 * @complexity O(L * P) where L is lines and P is points per line.
 */
ParseResult Parser::parse(const string& rangesFile,
                          const string& configFile) const {
    
    ParseResult res;
    parseRangesFile(rangesFile, res);
    if (res.success)
        parseConfigFile(configFile, res);
    return res;
}

/**
 * @brief Parses the live-ranges file.
 * 
 * @param filename Path to the file.
 * @param res The ParseResult to update.
 * 
 * @complexity O(L * P) where L is lines and P is points.
 */
void Parser::parseRangesFile(const string& filename, ParseResult& res) const {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open '" << filename << "'!\n";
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

/**
 * @brief Parses the configuration file.
 * 
 * @param filename Path to the file.
 * @param res The ParseResult to update.
 * 
 * @complexity O(L) where L is lines.
 */
void Parser::parseConfigFile(const string& filename, ParseResult& res) const {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open '" << filename << "'!\n";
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


/**
 * @brief Parses one live-range line.
 * 
 * Extracts variable name and program points.
 * 
 * @param line The raw line string.
 * @param res The ParseResult to update.
 * 
 * @complexity O(P) where P is the number of tokens.
 */
void Parser::parseRangeLine(const string& line, ParseResult& res) const {
    size_t colon = line.find(':');
    if (colon == string::npos) {
        cerr << "Line without ':' ignored: " << line << "\n";
        return;
    }

    LiveRange lr;
    lr.variable = trim(line.substr(0, colon));

    if (lr.variable.empty()) {
        cerr << "Empty variable name. Line ignored.\n";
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
            cerr << "Invalid line number '" << tok << "' in '"
                 << lr.variable << "'. Ignored.\n";
            continue;
        }

        lr.points.insert(pp);
    }

    if (lr.points.empty()) {
        cerr << "Empty live range for '" << lr.variable << "'. Ignored.\n";
        return;
    }

    res.liveRanges.push_back(lr);
}

/**
 * @brief Parses one config line.
 * 
 * Recognises keys for registers and algorithm selection.
 * 
 * @param line The raw line string.
 * @param res The ParseResult to update.
 * 
 * @complexity O(1)
 */
void Parser::parseConfigLine(const string& line, ParseResult& res) const {
    size_t colon = line.find(':');
    if (colon == string::npos) {
        cerr << "Config line without ':' : " << line << "\n";
        return;
    }

    string key   = trim(line.substr(0, colon));
    string value = trim(line.substr(colon + 1));

    if (key == "registers") {
        int n = toInt(value);
        if (n <= 0) {
            cerr << "Error: 'registers' must be > 0. Received: " << value << "\n";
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
            cerr << "Unknown algorithm: '" << modeName << "'. Using 'basic'.\n";
            res.config.algorithm = AlgorithmType::BASIC;
        }

        if (parts.size() >= 2)
            res.config.algorithmParam = toInt(trim(parts[1]));
    }
    else {
        cerr << "Unknown key ignored: " << key << "\n";
    }
}



/**
 * @brief Removes comments starting with '#' from a line.
 * 
 * @param line The original line string.
 * @return The line without comments.
 * 
 * @complexity O(L) where L is the line length.
 */
string Parser::stripComment(const string& line) const {
    size_t pos = line.find('#');
    return (pos == string::npos) ? line : line.substr(0, pos);
}

/**
 * @brief Trims leading/trailing whitespace and optional quotes.
 * 
 * @param s The string to trim.
 * @return The trimmed string.
 * 
 * @complexity O(L) where L is the string length.
 */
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

/**
 * @brief Splits a string by a given character separator.
 * 
 * @param s The string to split.
 * @param sep The separator character.
 * @return A vector of split string tokens.
 * 
 * @complexity O(L) where L is the string length.
 */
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

/**
 * @brief Safely converts a string to an integer.
 * 
 * @param s The string to convert.
 * @return The integer value, or 0 if conversion fails.
 * 
 * @complexity O(L) where L is the string length.
 */
int Parser::toInt(const string& s) const {
    try {
        return stoi(s);
    } catch (...) {
        cerr << "Error: Failed to convert '" << s << "' to number. Assuming 0.\n";
        return 0;
    }
}
