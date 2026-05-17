#ifndef PARSER_H
#define PARSER_H
#include "../include/DataTypes.h"
#include <string>
#include <vector>

/**
 * @brief Parses input files (ranges and config) into a ParseResult.
 */
class Parser {
public:
    /**
     * @brief Parses the live-ranges and config files.
     *
     * @param rangesFile Path to the live-ranges input file.
     * @param configFile Path to the config file.
     * @return ParseResult containing the parsed data or failure state.
     *
     * @complexity O(L * P) where L is lines and P is points per line.
     */
    ParseResult parse(const std::string& rangesFile,
                      const std::string& configFile) const;

private:
    /** @brief Parses the entire ranges file line by line. */
    void parseRangesFile(const std::string& filename, ParseResult& res) const;
    
    /** @brief Parses the entire config file line by line. */
    void parseConfigFile(const std::string& filename, ParseResult& res) const;

    /** @brief Parses a single live-range line and updates the result. */
    void parseRangeLine (const std::string& line,     ParseResult& res) const;
    
    /** @brief Parses a single config line and updates the result. */
    void parseConfigLine(const std::string& line,     ParseResult& res) const;

    /** @brief Removes leading and trailing whitespace. */
    std::string              trim        (const std::string& s)          const;
    
    /** @brief Strips inline comments starting with '//'. */
    std::string              stripComment(const std::string& line)       const;
    
    /** @brief Splits a string by a given character separator. */
    std::vector<std::string> splitBy     (const std::string& s, char sep) const;
    
    /** @brief Converts a string to an integer, throwing on failure. */
    int                      toInt       (const std::string& s)          const;
};

#endif // PARSER_H
