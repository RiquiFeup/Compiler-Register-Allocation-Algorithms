#include "../include/Menu.h"

#include <iostream>
#include <fstream>
#include <algorithm>
#include "../include/Parser.h"
#include "../include/WebBuilder.h"
#include "../include/InterferenceGraph.h"
#include "../include/ColorGraph.h"
#include "../include/WebSplitting.h"
#include <climits>
#include <vector>

using namespace std;

/**
 * @brief Initialises the Menu to its clean state (no data loaded).
 */
Menu::Menu() : dataLoaded(false), rangesFile(""), configFile("") {}

/**
 * @brief Runs the interactive menu until the user selects option 0 (Exit).
 */
void Menu::run()
{
    while (true)
    {
        printHeader();
        int choice = showMainMenu();

        switch (choice)
        {
        case 1:
            handleLoadFiles();
            break;
        case 2:
            handleShowData();
            break;
        case 3:
            handleBasicAllocation();
            break;
        case 4:
            handleSpillingAllocation();
            break;
        case 5:
            handleSplittingAllocation();
            break;
        case 6:
            handleFreeAllocation();
            break;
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

    auto truncate = [](const string &s, size_t maxLen) -> string
    {
        if (s.size() <= maxLen)
            return s + string(maxLen - s.size(), ' ');
        return "..." + s.substr(s.size() - (maxLen - 3));
    };

    if (!rangesFile.empty())
    {
        cout << "|  Ranges : " << truncate(rangesFile, 37) << "|\n";
        cout << "|  Config : " << truncate(configFile, 37) << "|\n";
    }
    else
    {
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
    if (!(cin >> choice))
    {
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
void Menu::showError(const string &msg) const
{
    cout << "\n  [!] " << msg << "\n";
    waitEnter();
}

/** @brief Prints a success checkmark (no blocking wait). */
void Menu::showSuccess(const string &msg) const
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

    Parser parser;
    ParseResult result = parser.parse(rFile, cFile);

    if (!result.success)
    {
        showError("Failed to parse one or both files. Check paths and format.");
        return;
    }

    data = result;
    rangesFile = rFile;
    configFile = cFile;
    webs = WebBuilder::buildWebs(data.liveRanges);
    dataLoaded = true;

    showSuccess("Loaded " + to_string(data.liveRanges.size()) +
                " live-range entries. Built " + to_string(webs.size()) +
                " webs. Registers: " + to_string(data.config.registers) + ".");
    waitEnter();
}

// ─── Show data (T1.2) ─────────────────────────────────────────────────────

void Menu::handleShowData() const
{
    if (!dataLoaded)
    {
        showError("No data loaded. Use option [1] first.");
        return;
    }

    printHeader();
    cout << "  -- Live Ranges (" << data.liveRanges.size() << " entries) --\n\n";

    // Print each raw live range
    for (const auto &lr : data.liveRanges)
    {
        cout << "  " << lr.variable << ": ";
        auto it = lr.points.begin();
        for (size_t i = 0; i < lr.points.size(); ++i, ++it)
        {
            cout << it->line;
            if (it->marker != '\0')
                cout << it->marker;
            if (i + 1 < lr.points.size())
                cout << ", ";
        }
        cout << "\n";
    }

    cout << "\n  -- Constructed Webs (" << webs.size() << " webs) --\n\n";
    for (const auto &w : webs)
    {
        cout << "  web" << w.id << " (" << w.variable << "): ";

        auto it = w.points.begin();
        for (size_t i = 0; i < w.points.size(); ++i, ++it)
        {
            cout << it->line;
            if (it->marker != '\0')
                cout << it->marker;
            if (i + 1 < w.points.size())
                cout << ", ";
        }
        cout << "\n";
    }

    cout << "\n  -- Configuration --\n\n";
    cout << "  Registers  : " << data.config.registers << "\n";
    cout << "  Algorithm  : " << algorithmToString(data.config.algorithm, data.config.algorithmParam) << "\n";
    cout << "  Output file: " << data.config.outputFile << "\n";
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
 * Builds the interference graph, runs ColorGraph::colorGraph, prints the
 * result to the terminal, and writes the output file.
 *
 * @complexity O(W² · N) — dominated by ColorGraph::colorGraph.
 */
void Menu::handleBasicAllocation() const
{
    if (!dataLoaded)
    {
        showError("No data loaded. Use option [1] first.");
        return;
    }
    printHeader();
    cout << "  -- Basic Register Allocation (T2.1) --\n";

    InterferenceGraph ig(webs);
    ig.print();

    AllocationResult result = ColorGraph::colorGraph(webs, ig, data.config.registers);

    if (!result.feasible)
    {
        cerr << "Warning: Register allocation was not feasible with "
             << data.config.registers << " register(s). "
             << "Some webs assigned to memory.\n";
    }

    printAllocationResult(result);
    writeOutput(result, data.config.outputFile);
    showSuccess("Output written to: " + data.config.outputFile);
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
    if (!dataLoaded)
    {
        showError("No data loaded. Use option [1] first.");
        return;
    }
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
 * When basic coloring fails, this variant splits up to K webs at chosen
 * program points, reduces interference graph connectivity, and retries.
 */
void Menu::handleSplittingAllocation() const
{
    if (!dataLoaded)
    {
        showError("No data loaded. Use option [1] first.");
        return;
    }
    printHeader();
    cout << "  -- Allocation with Web Splitting (T2.3) --\n";

    InterferenceGraph ig(webs);
    ig.print();

    const int N = data.config.registers;
    const int K = data.config.algorithmParam;

    AllocationResult result = WebSplitting::allocateWithSplitting(webs, N, K);

    if (!result.splits.empty())
    {
        cout << "\n  -- Splits performed --\n";
        for (const auto &event : result.splits)
            cout << "  Split web" << event.originalId << " (" << event.originalVariable
                 << ") at line " << event.cutLine << " -> "
                 << event.originalVariable << "_A, "
                 << event.originalVariable << "_B\n";
    }

    printAllocationResult(result);
    writeOutput(result, data.config.outputFile);

    if (result.feasible)
        showSuccess("Output written to: " + data.config.outputFile);
    else
        cout << "\n  [!] Allocation INFEASIBLE after " << K << " split(s).\n";

    waitEnter();
}

// ─── T2.4: stub ──────────────────────────────────────────────────────────

void Menu::handleFreeAllocation() const
{
    if (!dataLoaded)
    {
        showError("No data loaded. Use option [1] first.");
        return;
    }
    printHeader();
    cout << "  -- Free Allocation Algorithm (T2.4) --\n";
    showNotImplemented();
}

/**
 * @brief Pretty-prints an AllocationResult to stdout for the interactive menu.
 *
 * Mirrors the file format (spec Figures 11 & 12) with extra labels and
 * spacing for human readability.  Shows each web's variable name alongside
 * the assigned register (or "M" for spilled webs).
 *
 * @param result  The allocation to display.
 * @complexity O(W * P)
 */
void Menu::printAllocationResult(const AllocationResult &result) const
{
    cout << "\n  -- Allocation Result --\n\n";
    cout << "  Webs: " << result.webs.size() << "\n";

    for (const auto &w : result.webs)
        cout << "  web" << w.id << " (" << w.variable << "): "
             << w.getPointsAsString() << "\n";

    cout << "\n  Registers used: " << result.registersUsed << "\n";
    for (const auto &w : result.webs)
    {
        cout << "  ";
        if (w.isSpilled())
            cout << "M  <- web" << w.id << " (" << w.variable << ")\n";
        else
            cout << "r" << w.reg << " <- web" << w.id
                 << " (" << w.variable << ")\n";
    }

    if (!result.feasible)
        cout << "\n  [!] Allocation INFEASIBLE: all webs assigned to memory.\n";
    else
        cout << "\n  [V] Allocation successful.\n";
    cout << "\n";
}

/**
 * @brief Serialises an AllocationResult to a plain-text file.
 * @complexity O(W * P).
 */
void Menu::writeOutput(const AllocationResult &result,
                       const string &filename)
{
    ofstream out(filename);
    if (!out.is_open())
    {
        cerr << "Error: Could not write to output file '" << filename << "'\n";
        return;
    }

    out << "# Total number of webs followed by the listing of the program points of each one\n";
    out << "# program points in each web are sorted in ascending order\n";
    out << "webs: " << result.webs.size() << "\n";

    for (const auto &w : result.webs)
        out << "web" << w.id << ": " << w.getPointsAsString() << "\n";

    out << "# Total number of registers used, followed by assignment to webs\n";
    out << "registers: " << result.registersUsed << "\n";

    for (const auto &w : result.webs)
    {
        if (w.isSpilled())
            out << "M: web" << w.id << "\n";
        else
            out << "r" << w.reg << ": web" << w.id << "\n";
    }
}
