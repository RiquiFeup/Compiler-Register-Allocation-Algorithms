#ifndef DATATYPES_H
#define DATATYPES_H

#include <string>
#include <vector>
#include <set>

/**
 * @brief A single annotated instruction line number inside a live range.
 *
 * The marker follows the project spec:
 *   '+'  → this point is a definition (write) of the variable
 *   '-'  → this point is the last use (read) of the variable in this range
 *   '\0' → intermediate point
 */
struct ProgramPoint
{
    int line = 0;       ///< Instruction line number
    char marker = '\0'; ///< '+', '-', or '\0'

    bool isDef() const { return marker == '+'; }
    bool isLastUse() const { return marker == '-'; }
    bool isIntermed() const { return marker == '\0'; }

    bool operator<(const ProgramPoint &o) const
    {
        if (line != o.line)
            return line < o.line;
        return marker < o.marker;
    }
    bool operator==(const ProgramPoint &o) const
    {
        return line == o.line && marker == o.marker;
    }
};

/**
 * @brief One raw live-range entry as read from the ranges input file.
 *
 * A single variable may produce multiple LiveRange objects
 *
 * Example file line:  i: 9+,10,11,12-
 * → variable = "i",  points = [{9,'+'},{10,'\0'},{11,'\0'},{12,'-'}]
 */
struct LiveRange
{
    std::string variable;          ///< Variable name  (e.g. "sum", "i", "t0")
    std::set<ProgramPoint> points; ///< Points in file order
};

/**
 * @brief A web is the union of all live ranges of a variable whose
 *        program-point sets share at least one element.
 *
 * Webs are the nodes of the interference graph, and the targets of
 * register assignment. If two webs interfere (coexist at some program point)
 * they cannot share a physical register.
 *
 */
struct Web
{
    int id = 0;
    std::string variable;
    std::set<ProgramPoint> points; // para output ordenado com +/-
    std::set<int> lineSet;         // para interferência em O(log N)
    int reg = -1;

    bool isAssigned() const { return reg >= 0; }
    bool isSpilled() const { return reg == -2; }

    bool operator==(const Web &o) const { return id == o.id; }
    bool operator<(const Web &o) const { return id < o.id; }

    /**
     * @brief Serialises the web's program points to the canonical comma-separated
     *        string used in both the output file and the terminal display.
     *
     * Example: "1+,2,3-"
     */
    std::string getPointsAsString() const
    {
        std::string res;
        auto it = points.begin();
        for (size_t i = 0; i < points.size(); ++i, ++it)
        {
            res += std::to_string(it->line);
            if (it->marker != '\0')
                res += it->marker;
            if (i + 1 < points.size())
                res += ",";
        }
        return res;
    }
};

/**
 * @brief Identifies which allocation algorithm the config file requests.
 */
enum class AlgorithmType
{
    BASIC,     ///< T2.1 – greedy graph coloring, no spilling/splitting
    SPILLING,  ///< T2.2 – greedy coloring + selective web spilling
    SPLITTING, ///< T2.3 – greedy coloring + selective web splitting
    FREE       ///< T2.4 – custom algorithm
};

/**
 * @brief Converts an AlgorithmType enum to its canonical string representation.
 *
 * The optional parameter k is appended for parameterised algorithms.
 * Use this instead of local lambdas or magic strings throughout the project.
 */
inline std::string algorithmToString(AlgorithmType a, int k = 0)
{
    switch (a)
    {
    case AlgorithmType::BASIC:     return "basic";
    case AlgorithmType::SPILLING:  return "spilling, K=" + std::to_string(k);
    case AlgorithmType::SPLITTING: return "splitting, K=" + std::to_string(k);
    case AlgorithmType::FREE:      return "free";
    default:                       return "unknown";
    }
}

/**
 * @brief All settings parsed from the registers / algorithm config file.
 *
 */
struct Config
{
    int registers = 1;                              ///< Number of physical registers (K)
    AlgorithmType algorithm = AlgorithmType::BASIC; ///< Algorithm variant
    int algorithmParam = 0;                         ///< K parameter for spilling / splitting
    std::string outputFile = "allocation.txt";      ///< Path written by batch mode
};

/**
 * @brief Aggregates everything produced by the Parser.
 */
struct ParseResult
{
    std::vector<LiveRange> liveRanges; ///< Raw ranges from the ranges file
    Config config;                     ///< Settings from the config file
    bool success = true;
};

/**
 * @brief Represents a web splitting event.
 */
struct SplitEvent
{
    std::string originalVariable;
    int originalId;
    int cutLine;
};

/**
 * @brief Outcome of one complete register-allocation run.
 */
struct AllocationResult
{
    std::set<Web> webs;             ///< Webs with final register (or spill) assignments
    int registersUsed = 0;          ///< Distinct physical registers actually used
    bool feasible = true;           ///< false → some webs could not be coloured
    std::vector<SplitEvent> splits; ///< Track webs that underwent splitting
};

#endif // DATATYPES_H
