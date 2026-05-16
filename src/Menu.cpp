#include "../include/Menu.h"

using namespace std;
#include <iostream>
#include <fstream>
#include <algorithm>
#include "Parser.h"
#include "../include/Allocator.h"   // ← NEW: pulls in the allocation engine


/**
 * @brief Initialises the Menu to its clean state (no data loaded).
 */
Menu::Menu() : dataLoaded(false), rangesFile(""), configFile("") {}

/**
 * @brief Runs the interactive menu until the user selects option 0 (Exit).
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
 */
void Menu::printHeader() const
{
    cout << "+--------------------------------------------------+\n";
    cout << "|    Compiler Register Allocation Tool  v1.0       |\n";
    cout << "+--------------------------------------------------+\n";

    auto truncate = [](const string& s, size_t maxLen) -> string {
        if (s.size() <= maxLen) return s + string(maxLen - s.size(), ' ');
        return "..." + s.substr(s.size() - (maxLen - 3));
    };

    if (!rangesFile.empty()) {
        cout << "|  Ranges : " << truncate(rangesFile, 37) << "|\n";
        cout << "|  Config : " << truncate(configFile, 37) << "|\n";
    } else {
        cout << "|  No input files loaded                           |\n";
        cout << "|                                                  |\n";
    }

    cout << "+--------------------------------------------------+\n";
}

/**
 * @brief Renders the main option list and reads one integer choice from stdin.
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
        getline(cin, dummy);
        return -1;
    }
    string dummy;
    getline(cin, dummy);
    return choice;
}

/** @brief Prints an error message followed by an Enter prompt. */
void Menu::showError(const string& msg) const
{
    cout << "\n  [!] " << msg << "\n";
    waitEnter();
}

/** @brief Prints a success checkmark. */
void Menu::showSuccess(const string& msg) const
{
    cout << "\n  [V] " << msg << "\n";
}

/** @brief Prints a "not implemented" notice and waits for Enter. */
void Menu::showNotImplemented() const
{
    cout << "\n  [~] Not implemented yet.\n";
    waitEnter();
}

/** @brief Blocks until the user presses Enter. */
void Menu::waitEnter() const
{
    cout << "\n  Press Enter to continue...";
    string dummy;
    getline(cin, dummy);
}

// ─── File loading (T1.2) ──────────────────────────────────────────────────

void Menu::handleLoadFiles()
{
    printHeader();
    cout << "  -- Load Input Files --\n\n";

    string rFile, cFile;
    cout << "  Live-ranges file path : ";
    getline(cin, rFile);
    cout << "  Config file path      : ";
    getline(cin, cFile);

    Parser      parser;
    ParseResult result = parser.parse(rFile, cFile);

    if (!result.success) {
        showError("Failed to parse one or both files. Check paths and format.");
        return;
    }

    data        = result;
    rangesFile  = rFile;
    configFile  = cFile;
    dataLoaded  = true;

    showSuccess("Loaded " + to_string(data.liveRanges.size()) +
                " live-range entries.  Registers: " +
                to_string(data.config.registers) + ".");
    waitEnter();
}

// ─── Show data (T1.2) ─────────────────────────────────────────────────────

void Menu::handleShowData() const
{
    if (!dataLoaded) {
        showError("No data loaded. Use option [1] first.");
        return;
    }

    printHeader();
    cout << "  -- Live Ranges (" << data.liveRanges.size() << " entries) --\n\n";

    for (const auto& lr : data.liveRanges) {
        cout << "  " << lr.variable << ": ";
        for (size_t i = 0; i < lr.points.size(); ++i) {
            const auto& p = lr.points[i];
            cout << p.line;
            if (p.marker != '\0') cout << p.marker;
            if (i + 1 < lr.points.size()) cout << ", ";
        }
        cout << "\n";
    }

    auto algoName = [](AlgorithmType a, int k) -> string {
        switch (a) {
            case AlgorithmType::BASIC:    return "basic";
            case AlgorithmType::SPILLING: return "spilling, K=" + to_string(k);
            case AlgorithmType::SPLITTING:return "splitting, K=" + to_string(k);
            case AlgorithmType::FREE:     return "free";
        }
        return "?";
    };

    cout << "\n  -- Configuration --\n\n";
    cout << "  Registers  : " << data.config.registers << "\n";
    cout << "  Algorithm  : " << algoName(data.config.algorithm,
                                          data.config.algorithmParam) << "\n";
    cout << "  Output     : " << data.config.outputFile << "\n";

    waitEnter();
}

static void printAndWrite(const AllocationResult& result,
                          const string&           outputFile)
{
    cout << "\n  -- Result --\n\n";
    cout << "  Webs : " << result.webs.size() << "\n";

    for (const auto& w : result.webs) {
        cout << "  web" << w.id << " [" << (w.isSpilled() ? "M" : "r" + to_string(w.reg)) << "]: ";
        vector<ProgramPoint> sorted = w.points;
        sort(sorted.begin(), sorted.end());
        for (size_t i = 0; i < sorted.size(); ++i) {
            cout << sorted[i].line;
            if (sorted[i].marker != '\0') cout << sorted[i].marker;
            if (i + 1 < sorted.size()) cout << ", ";
        }
        cout << "\n";
    }

    cout << "\n  Registers used : " << result.registersUsed << "\n";
    if (!result.feasible)
        cout << "  [!] Allocation not feasible with the given register count.\n";

    if (!outputFile.empty()) {
        ofstream out(outputFile);
        if (!out.is_open()) {
            cerr << "[ERRO] Cannot write to '" << outputFile << "'\n";
        } else {
            out << "# Total number of webs followed by the listing of the program points of each one\n";
            out << "# program points in each web are sorted in ascending order\n";
            out << "webs: " << result.webs.size() << "\n";

            for (const auto& w : result.webs) {
                out << "web" << w.id << ": ";
                vector<ProgramPoint> sorted = w.points;
                sort(sorted.begin(), sorted.end());
                for (size_t i = 0; i < sorted.size(); ++i) {
                    out << sorted[i].line;
                    if (sorted[i].marker != '\0') out << sorted[i].marker;
                    if (i + 1 < sorted.size()) out << ",";
                }
                out << "\n";
            }

            out << "# Total number of registers used, followed by assignment to webs\n";
            out << "registers: " << result.registersUsed << "\n";

            for (const auto& w : result.webs) {
                if (w.isSpilled())
                    out << "M: web" << w.id << "\n";
                else
                    out << "r" << w.reg << ": web" << w.id << "\n";
            }

            cout << "  Output written to: " << outputFile << "\n";
        }
    }
}

// ─── T2.1: Basic allocation ───────────────────────────────────────────────

/**
 * @brief [T2.1] Greedy graph-colouring register allocation.
 *
 * Builds the interference graph from the loaded webs and applies the
 * greedy colouring algorithm described in Figure 9 of the spec.
 *
 * @complexity O(W^2) where W = number of webs.
 */
void Menu::handleBasicAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  -- Basic Register Allocation (T2.1) --\n";
    cout << "  Registers available: " << data.config.registers << "\n";

    Allocator        alloc;
    AllocationResult result = alloc.runBasic(data);

    printAndWrite(result, data.config.outputFile);
    waitEnter();
}

// ─── T2.2: Spilling allocation ────────────────────────────────────────────

/**
 * @brief [T2.2] Greedy colouring with web spilling (up to K webs).
 *
 * When basic colouring fails with the given register count, this variant
 * selects up to K webs to spill (assign to memory), removes them from the
 * interference graph, and retries colouring.
 *
 * Spilling heuristic:
 *   1st priority – web with highest degree (most interference edges).
 *   Tie-break    – web with fewest program points (cheapest memory cost).
 *
 * @complexity O(K * W^2).
 */
void Menu::handleSpillingAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  -- Allocation with Web Spilling (T2.2) --\n";
    cout << "  Registers available : " << data.config.registers << "\n";
    cout << "  Max webs to spill K : " << data.config.algorithmParam << "\n";

    Allocator        alloc;
    AllocationResult result = alloc.runSpilling(data);

    printAndWrite(result, data.config.outputFile);
    waitEnter();
}

// ─── T2.3: Splitting allocation ──────────────────────────────────────────

/**
 * @brief [T2.3] Greedy colouring with web splitting (up to K webs).
 *
 * When basic colouring fails with the given register count, this variant
 * selects up to K webs to split (divide into multiple parts), rebuilds the
 * interference graph, and retries colouring.
 *
 * Splitting heuristic:
 *   1st priority – web with highest degree (most interference edges).
 *   Tie-break    – web with most program points (largest candidate for splitting).
 *
 * Strategy: Splits are done by dividing the program points of a web by line
 * number into roughly equal halves, potentially reducing interference density.
 *
 * @complexity O(K * W^2 * P).
 */
void Menu::handleSplittingAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  -- Allocation with Web Splitting (T2.3) --\n";
    cout << "  Registers available : " << data.config.registers << "\n";
    cout << "  Max webs to split K : " << data.config.algorithmParam << "\n";

    Allocator        alloc;
    AllocationResult result = alloc.runSplitting(data);

    printAndWrite(result, data.config.outputFile);
    waitEnter();
}

// ─── T2.4: stub ──────────────────────────────────────────────────────────

void Menu::handleFreeAllocation() const
{
    if (!dataLoaded) { showError("No data loaded. Use option [1] first."); return; }
    printHeader();
    cout << "  -- Free Allocation Algorithm (T2.4) --\n";
    showNotImplemented();
}

/**
 * @brief Serialises an AllocationResult to a plain-text file.
 * @complexity O(W * P).
 */
void Menu::writeOutput(const AllocationResult& result,
                       const string& filename) const
{
    ofstream out(filename);
    if (!out.is_open()) {
        cerr << "[ERRO] Nao foi possivel escrever em '" << filename << "'\n";
        return;
    }

    out << "# Total number of webs followed by the listing of the program points of each one\n";
    out << "# program points in each web are sorted in ascending order\n";
    out << "webs: " << result.webs.size() << "\n";

    for (const auto& w : result.webs) {
        out << "web" << w.id << ": ";
        vector<ProgramPoint> sorted = w.points;
        sort(sorted.begin(), sorted.end());
        for (size_t i = 0; i < sorted.size(); ++i) {
            out << sorted[i].line;
            if (sorted[i].marker != '\0') out << sorted[i].marker;
            if (i + 1 < sorted.size()) out << ",";
        }
        out << "\n";
    }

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