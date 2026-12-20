#ifndef GUI_H
#define GUI_H

#include <string>
using namespace std;

class RegularCounter;
class ExpressCounter;
class PriorityQueue;
class Customer;
class ProductList;
class TransactionList;

// Read-only snapshot view passed to the GUI renderer.
// No simulation data is copied or stored in external/STL containers.
struct GuiView {
    int currentTime;
    int revenue;
    int doneCount;
    int totalTransactions;
    int leftCount;
    int rejectedUnits;
    int switchedCount;
    int lowStockLimit;
    bool switchModeEnabled;
    bool simulationFinished;

    RegularCounter** regularCounters;
    int regCount;
    const int* regState;
    const int* regBreakEnd;
    Customer* const* regCurrent;

    ExpressCounter** expressCounters;
    int expCount;
    const int* expState;
    const int* expBreakEnd;

    const PriorityQueue* expressQueue;
    ProductList* products;
    const TransactionList* transactions;
};

// Callback interface connecting the GUI directly to the real simulation engine
struct GuiCallbacks {
    void* engineContext;
    void (*stepFunc)(void* ctx);
    bool (*isFinishedFunc)(void* ctx);
    void (*fillViewFunc)(void* ctx, GuiView& view);
};

// Runs the graphical window (Windows GDI+) driven directly by the base simulation engine.
// On non-Windows platforms, prints a short notice and returns false.
bool runSimulationGUI(const GuiCallbacks& callbacks, const string& inputFileName);

#endif
