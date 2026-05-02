#include "../include/Menu.h"

using namespace std;
#include <iostream>
#include <fstream>
#include <algorithm>


/**
 * @brief Initialises the Menu to its clean state (no data loaded).
 */
Menu::Menu() : dataLoaded(false), rangesFile(""), configFile("") {}

/**
 * @brief Runs the interactive menu until the user selects option 0 (Exit).
 *
 * Each iteration clears the screen, prints the header, displays the menu,
 * reads one integer from stdin and dispatches to the appropriate handler.
 */
void Menu::run()
{
    while (true) {
        printHeader();
        int choice = showMainMenu();

        switch (choice) {
            case 1: handleLoadFiles();          break;
            case 2: handleShowData();           break;
            case 3: handleBasicAllocation();    break;
            case 4: handleSpillingAllocation(); break;
            case 5: handleSplittingAllocation();break;
            case 6: handleFreeAllocation();     break;
            case 0:
                cout << "\n  Goodbye!\n\n";
                return;
            default:
                showError("Invalid option. Please try again.");
        }
    }
}

/**
 * @brief Clears the terminal and prints the header box.
 *
 */
void Menu::printHeader() const
{
    cout << "╔══════════════════════════════════════════════╗\n";
    cout << "║    Compiler Register Allocation Tool  v1.0   ║\n";
    cout << "╠══════════════════════════════════════════════╣\n";

    auto truncate = [](const string& s, size_t maxLen) -> string {
        if (s.size() <= maxLen) return s + string(maxLen - s.size(), ' ');
        return "..." + s.substr(s.size() - (maxLen - 3));
    };

    if (!rangesFile.empty()) {
        cout << "║  Ranges : " << truncate(rangesFile, 35) << "║\n";
        cout << "║  Config : " << truncate(configFile, 35) << "║\n";
    } else {
        cout << "║  No input files loaded                       ║\n";
        cout << "║                                              ║\n";
    }

    cout << "╚══════════════════════════════════════════════╝\n";
}

/**
 * @brief Renders the main option list and reads one integer choice from stdin.
 *
 * Options that require data loaded are visually dimmed if no data is present.
 * Invalid input (non-integer) clears the stream and returns -1 to avoid
 * an infinite busy loop.
 *
 * @return Integer option chosen by the user, or -1 on bad input.
 */
int Menu::showMainMenu() const
{
    cout << "\n";
    cout << "  [1] Load input files\n";
    cout << "  [2] Show loaded data\n";
    cout << "  [3] Basic register allocation      (T2.1)\n";
    cout << "  [4] Allocation with web spilling   (T2.2)\n";
    cout << "  [5] Allocation with web splitting  (T2.3)\n";
    cout << "  [6] Free allocation algorithm      (T2.4)\n";
    cout << "  [0] Exit\n";
    cout << "\n  > ";

    int choice;
    if (!(cin >> choice)) {
        cin.clear();
        string dummy;
        getline(cin, dummy); // clear bad input
        return -1;
    }
    string dummy;
    getline(cin, dummy); // clear the remaining newline
    return choice;
}

/** @brief Prints an error message followed by an Enter prompt. */
void Menu::showError(const string& msg) const
{
    cout << "\n  [!] " << msg << "\n";
    waitEnter();
}

/** @brief Prints a success checkmark (no blocking wait). */
void Menu::showSuccess(const string& msg) const
{
    cout << "\n  [✓] " << msg << "\n";
}

/** @brief Prints a "not implemented" notice and waits for Enter. */
void Menu::showNotImplemented() const
{
    cout << "\n  [~] Not implemented yet.\n";
    waitEnter();
}

/** @brief Blocks until the user presses Enter, flushing any stale input first. */
void Menu::waitEnter() const
{
    cout << "\n  Press Enter to continue...";
    string dummy;
    getline(cin, dummy);
}

/**
 * @brief [T1.2] Prompts for both file paths, invokes the Parser and stores
 *        the result in `data`.
 *
 * On success dataLoaded is set to true and the file paths are remembered for
 * display in the header.  On failure the existing data is left unchanged so
 * the user can retry without losing a previously good load.
 */
void Menu::handleLoadFiles()
{
    printHeader();
    cout << "  ── Load Input Files ───────────────────────────\n\n";

    string rFile, cFile;

    cout << "  Live-ranges file path : ";
    getline(cin, rFile);

    cout << "  Config file path      : ";
    getline(cin, cFile);

    ifstream inRanges(rFile);
    ifstream inConfig(cFile);

    if (!inRanges.is_open() || !inConfig.is_open()) {
        showError("Failed to open one or both files. Check paths and format.");
        return;
    }

    // --- TEMPORARY MOCK FOR TESTING ---
    /*
    Parser      parser;
    ParseResult result = parser.parse(rFile, cFile);

    if (!result.success) {
        showError("Failed to parse one or both files. Check paths and format.");
        return;
    }

    // Commit
    data        = result;
    */

    data.success = true;
    data.liveRanges.push_back({"mock_var", {{1, '+'}, {2, '\0'}, {3, '-'}}});
    data.config.registers = 4;
    data.config.algorithm = AlgorithmType::BASIC;

    rangesFile  = rFile;
    configFile  = cFile;
    dataLoaded  = true;

    showSuccess("Loaded " + to_string(data.liveRanges.size()) +
                " live-range entries.  Registers: " +
                to_string(data.config.registers) + ".");
    waitEnter();
}

/**
 * @brief [T1.2] Dumps all parsed live ranges and configuration to the terminal.
 *
 * Iterates over the raw LiveRange vector (in parse order) and prints each
 * variable with its annotated program points.  Also prints the active
 * configuration (registers, algorithm, parameter).
 */
void Menu::handleShowData() const
{
    if (!dataLoaded) {
        showError("No data loaded. Use option [1] first.");
        return;
    }

    printHeader();
    cout << "  ── Live Ranges (" << data.liveRanges.size() << " entries) ─────────────────\n\n";

    // Print each raw live range
    for (const auto& lr : data.liveRanges) {
        cout << "  " << lr.variable << "	" << ": ";
        for (size_t i = 0; i < lr.points.size(); ++i) {
            const auto& p = lr.points[i];
            cout << p.line;
            if (p.marker != '\0') cout << p.marker;
            if (i + 1 < lr.points.size()) cout << ", ";
        }
        cout << "\n";
    }

    // Config summary
    auto algoName = [](AlgorithmType a, int k) -> string {
        switch (a) {
            case AlgorithmType::BASIC:    return "basic";
            case AlgorithmType::SPILLING: return "spilling, K=" + to_string(k);
            case AlgorithmType::SPLITTING:return "splitting, K=" + to_string(k);
            case AlgorithmType::FREE:     return "free";
        }
        return "?";
    };

    cout << "\n  ── Configuration ───────────────────────────────\n\n";
    cout << "  Registers  : " << data.config.registers << "\n";
    cout << "  Algorithm  : " << algoName(data.config.algorithm,
                                               data.config.algorithmParam) << "\n";
    cout << "  Output     : " << data.config.outputFile << "\n";

    waitEnter();
}

/**
 * @brief [T2.1] Greedy graph-coloring register allocation.
 *
 * Will build the interference graph from the loaded webs and apply the
 * greedy coloring algorithm described in Figure 9 of the project spec.
 *
 * @note Not implemented yet.
 */
void Menu::handleBasicAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  ── Basic Register Allocation (T2.1) ────────────\n";
    showNotImplemented();
}

/**
 * @brief [T2.2] Greedy coloring with web spilling (up to K webs).
 *
 * When basic coloring fails with the given register count, this variant
 * selects up to K webs to spill (assign to memory), removes them from the
 * interference graph, and retries coloring.
 *
 * @note Not implemented yet.
 */
void Menu::handleSpillingAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  ── Allocation with Web Spilling (T2.2) ─────────\n";
    cout << "  K = " << data.config.algorithmParam << "\n";
    showNotImplemented();
}

/**
 * @brief [T2.3] Greedy coloring with web splitting (up to K webs).
 *
 * When basic coloring fails, this variant splits up to K webs at chosen
 * program points, reduces interference graph connectivity, and retries.
 *
 * @note Not implemented yet.
 */
void Menu::handleSplittingAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  ── Allocation with Web Splitting (T2.3) ────────\n";
    cout << "  K = " << data.config.algorithmParam << "\n";
    showNotImplemented();
}

/**
 * @brief [T2.4] Custom register allocation algorithm (free choice).
 *
 * @note Not implemented yet.
 */
void Menu::handleFreeAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  ── Free Allocation Algorithm (T2.4) ────────────\n";
    showNotImplemented();
}

/**
 * @brief Serialises an AllocationResult to a plain-text file.
 *
 * Follows the output format from Figures 11 and 12 of the project spec:
 *  - Section 1: web list with sorted program points
 *  - Section 2: register-to-web assignment (or "M" for spilled webs)
 *
 * @param result    The allocation to write.
 * @param filename  Destination file path.
 * @complexity O(W * P) where W = number of webs, P = max points per web.
 */
void Menu::writeOutput(const AllocationResult& result,
                        const string& filename) const
{
    ofstream out(filename);
    if (!out.is_open()) {
        cerr << "[ERRO] Nao foi possivel escrever em '" << filename << "'\n";
        return;
    }

    // ── Section 1: webs ──────────────────────────────────────────────────
    out << "# Total number of webs followed by the listing of the program points of each one\n";
    out << "# program points in each web are sorted in ascending order\n";
    out << "webs: " << result.webs.size() << "\n";

    for (const auto& w : result.webs) {
        out << "web" << w.id << ": ";

        // Sort a copy of the points by line number for the output
        vector<ProgramPoint> sorted = w.points;
        sort(sorted.begin(), sorted.end());

        for (size_t i = 0; i < sorted.size(); ++i) {
            out << sorted[i].line;
            if (sorted[i].marker != '\0') out << sorted[i].marker;
            if (i + 1 < sorted.size()) out << ",";
        }
        out << "\n";
    }

    // ── Section 2: register assignment ───────────────────────────────────
    out << "# Total number of registers used, followed by assignment to webs\n";
    out << "registers: " << result.registersUsed << "\n";

    for (const auto& w : result.webs) {
        if (w.isSpilled())
            out << "M: web" << w.id << "\n";
        else
            out << "r" << w.reg << ": web" << w.id << "\n";
    }

    if (!result.feasible)
        cerr << "[AVISO] Register allocation was not feasible with the provided register count.\n";
}
