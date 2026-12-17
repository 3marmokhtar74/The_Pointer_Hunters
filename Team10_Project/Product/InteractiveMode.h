#ifndef INTERACTIVE_MODE_H
#define INTERACTIVE_MODE_H

#include <iostream>
#include <string>
using namespace std;

class RegularCounter;
class ExpressCounter;
class PriorityQueue;
class Customer;

enum RunMode {
    SILENT_MODE = 1,
    INTERACTIVE_MODE = 2
};

// Encapsulated Interactive Console Mode controller compatible with Counter.h and Core.cpp.
// Follows all CIE 205 rules: no STL, no global variables, no data copying.
class InteractiveConsole {
private:
    RunMode mode;
    int lowStockLimit;

public:
    InteractiveConsole(int lowLimit = 10);

    RunMode getMode() const;
    bool isInteractive() const;
    void setMode(RunMode newMode);

    int getLowStockLimit() const;
    void setLowStockLimit(int limit);

    // Step 0 (Startup): Ask user to choose Silent Mode or Interactive Mode.
    // Falls back safely to SILENT_MODE on EOF (Ctrl+D / Ctrl+Z / end of redirected input).
    RunMode askRunMode(istream& in = cin, ostream& out = cout);

    // Prints all required Page 14 sections at the end of timestep t without breaking encapsulation
    // and without copying products/customers.
    void printSnapshot(RegularCounter** regularCounters,
                       int regCount,
                       const int* regState,
                       const int* regBreakEnd,
                       Customer* const* regCurrent,
                       ExpressCounter** expressCounters,
                       int expCount,
                       const int* expState,
                       const int* expBreakEnd,
                       const PriorityQueue& expressQueue,
                       int currentTime,
                       int doneCount,
                       int transactionCount,
                       void (*printLowStock)(int, ostream&, void*) = nullptr,
                       void* catalogueContext = nullptr,
                       ostream& out = cout) const;

    // Waits for user input after printing the snapshot:
    // - Press Enter -> advance 1 timestep
    // - Type 'f' -> switch to Silent Mode and finish without pausing
    void waitForNextOrFinish(istream& in = cin, ostream& out = cout);

    // Called at the end of every timestep t in the Core simulation loop
    void onTimeStepEnd(RegularCounter** regularCounters,
                       int regCount,
                       const int* regState,
                       const int* regBreakEnd,
                       Customer* const* regCurrent,
                       ExpressCounter** expressCounters,
                       int expCount,
                       const int* expState,
                       const int* expBreakEnd,
                       const PriorityQueue& expressQueue,
                       int currentTime,
                       int doneCount,
                       int transactionCount,
                       void (*printLowStock)(int, ostream&, void*) = nullptr,
                       void* catalogueContext = nullptr,
                       istream& in = cin,
                       ostream& out = cout);
};

#endif
