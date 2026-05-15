#ifndef PARSER_H
#define PARSER_H
#include "../include/DataTypes.h"
#include <string>
#include <vector>

/**
 * @brief Parses the two input files (ranges + config) into a ParseResult.
 *
 * All data-type definitions (LiveRange, ProgramPoint, Web, Config, ParseResult,
 * AlgorithmType) live in DataTypes.h.  This class only provides the parsing logic.
 */
class Parser {
public:
    /**
     * @brief Reads and parses the live-ranges file and the config file.
     * @param rangesFile  Path to the live-ranges input file.
     * @param configFile  Path to the register / algorithm config file.
     * @return ParseResult with success=false on any I/O or parse error.
     * @complexity O(L * P) where L = lines in the ranges file, P = points per line.
     */
    ParseResult parse(const std::string& rangesFile,
                      const std::string& configFile) const;

private:
    void parseRangesFile(const std::string& filename, ParseResult& res) const;
    void parseConfigFile(const std::string& filename, ParseResult& res) const;

    void parseRangeLine (const std::string& line,     ParseResult& res) const;
    void parseConfigLine(const std::string& line,     ParseResult& res) const;

    std::string              trim        (const std::string& s)          const;
    std::string              stripComment(const std::string& line)       const;
    std::vector<std::string> splitBy     (const std::string& s, char sep) const;
    int                      toInt       (const std::string& s)          const;
};

#endif // PARSER_H
