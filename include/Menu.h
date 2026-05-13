#ifndef MENU_H
#define MENU_H

#include <string>
#include "DataTypes.h"
#include "ColorGraph.h"

/**
 * @brief Drives the interactive command-line interface and dispatches all
 *        user actions.
 *
 * The menu keeps a single ParseResult in memory (loaded by handleLoadFiles)
 * and passes it to each algorithm handler.  When running in batch mode the
 * menu is bypassed entirely — see main.cpp.
 */
class Menu {
public:
    Menu();

    /** @brief Starts the interactive event loop (blocks until the user exits). */
    void run();

    // ── Output helpers (also used by batch mode in main.cpp) ──────────────

    /**
     * @brief Writes the allocation result to a plain-text file following the
     *        format specified in the project description (Figures 11 & 12).
     * @param result    Allocation to serialise.
     * @param filename  Destination file path.
     */
    void writeOutput(const AllocationResult& result,
                     const std::string& filename) const;

    /**
     * @brief Pretty-prints an allocation result to stdout.
     *
     * Mirrors the file format but adds spacing and colour labels for
     * readability in the interactive menu.
     *
     * @param result  Allocation to display.
     */
    void printAllocationResult(const AllocationResult& result) const;

private:

    bool        dataLoaded;   ///< true once both input files have been parsed successfully
    std::string rangesFile;   ///< Last successfully loaded ranges file path
    std::string configFile;   ///< Last successfully loaded config file path
    ParseResult data;         ///< All parsed data currently in memory
    std::vector<Web> webs;       ///< Constructed webs (0-based sequential ids)


    /** @brief Clears the terminal and prints the application header box. */
    void printHeader() const;

    /**
     * @brief Prints the main menu and reads one integer choice from stdin.
     * @return The chosen option, or -1 on invalid input.
     */
    int  showMainMenu() const;

    /** @brief Prints an error message and waits for Enter. */
    void showError(const std::string& msg) const;

    /** @brief Prints a success message (no wait). */
    void showSuccess(const std::string& msg) const;

    /** @brief Prints a "not yet implemented" notice and waits for Enter. */
    void showNotImplemented() const;

    /** @brief Flushes stdin and blocks until the user presses Enter. */
    void waitEnter() const;

    // ── Menu handlers ─────────────────────────────────────────────────────

    /**
     * @brief [T1.2] Asks for both file paths, runs the Parser, and stores
     *        the result.  Sets dataLoaded = true on success.
     */
    void handleLoadFiles();

    /**
     * @brief [T1.2] Dumps the currently loaded live ranges, webs (once built),
     *        and config to the terminal.
     */
    void handleShowData() const;

    /**
     * @brief [T2.1] Greedy graph-coloring register allocation (basic).
     */
    void handleBasicAllocation() const;

    /**
     * @brief [T2.2] Register allocation with web spilling (up to K webs).
     *        Not implemented yet → shows stub message.
     */
    void handleSpillingAllocation() const;

    /**
     * @brief [T2.3] Register allocation with web splitting (up to K webs).
     *        Not implemented yet → shows stub message.
     */
    void handleSplittingAllocation() const;

    /**
     * @brief [T2.4] Custom / free register allocation algorithm.
     *        Not implemented yet → shows stub message.
     */
    void handleFreeAllocation() const;
};

#endif // MENU_H
