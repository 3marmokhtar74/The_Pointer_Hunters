#ifndef SMART_LANE_SWITCH_H
#define SMART_LANE_SWITCH_H

#include <iostream>
using namespace std;

class RegularCounter;
class ExpressCounter;
class PriorityQueue;
class Customer;

// 2D dynamic array storing walking distances between every pair of counters.
// Rows and columns use the exact counter order from the input file (0 .. N - 1).
class DistanceTable {
private:
    int** distances;
    int numCounters;

    void clear();

public:
    DistanceTable(int n);
    ~DistanceTable();

    int size() const;
    void setDistance(int fromIndex, int toIndex, int dist);
    int getDistance(int fromIndex, int toIndex) const;
    void loadFromStream(istream& in);
    void display(ostream& out = cout) const;

    // Reads an optional N x N distance matrix from the end of the input file
    // using a separate read-only stream (avoids tellg/seekg issues on Windows/MSVC).
    static bool loadOptionalDistanceTable(const string& filename, int eventsCount, DistanceTable& table);
};

struct SwitchResult {
    bool switched;
    int customerId;
    int fromCounterNum;
    bool fromIsExpress;
    int toCounterNum;
    bool toIsExpress;
    int walkingTime;
    int totalWaitingTime;

    SwitchResult();
};

// Bonus 3: Smart Lane Switching between Counters (compatible with Counter.h & Core.cpp)
class SmartLaneSwitcher {
private:
    int switchThreshold;

    struct SwitchContext {
        const SmartLaneSwitcher* switcher;
        RegularCounter** regularCounters;
        int regCount;
        const int* regState;
        const int* regTableIdx;
        Customer** regCurrent;
        ExpressCounter** expressCounters;
        int expCount;
        const int* expState;
        const int* expTableIdx;
        const DistanceTable* table;
        int fromQueueIdx;
        int currentTime;
        void (*serveFunc)(Customer*, int, int, void*);
        void* serveContext;
        void (*logFunc)(const SwitchResult&, int, void*);
        void* logContext;
        int switchedCount;
    };

    static void trySwitchCustomerCallback(Customer* cust, void* ctxPtr);

public:
    SmartLaneSwitcher(int threshold = 5);

    int getThreshold() const;
    void setThreshold(int threshold);

    bool isEligible(int currentTime, int checkInTime) const;

    // Returns counter target index in [0 .. regCount + expCount - 1], or -1 if none free:
    //   0 .. regCount - 1               -> regularCounters[targetIdx]
    //   regCount .. regCount+expCount-1 -> expressCounters[targetIdx - regCount]
    // Uses regTableIdx/expTableIdx to look up real input-file distances.
    // Prefers free Standard counters before free Express counters, then smallest distance.
    int findNearestAvailableCounter(const int* regState,
                                    const int* regTableIdx,
                                    Customer* const* regCurrent,
                                    int regCount,
                                    ExpressCounter** expressCounters,
                                    const int* expState,
                                    const int* expTableIdx,
                                    int expCount,
                                    const DistanceTable& table,
                                    int fromTableIdx) const;

    // Scans all Regular queues front-to-rear via encapsulated traverse() and switches
    // eligible waiting Regular customers to the nearest free counter.
    int processSwitching(RegularCounter** regularCounters,
                         int regCount,
                         const int* regState,
                         const int* regTableIdx,
                         Customer** regCurrent,
                         ExpressCounter** expressCounters,
                         int expCount,
                         const int* expState,
                         const int* expTableIdx,
                         const PriorityQueue& expressQueue,
                         const DistanceTable& table,
                         int currentTime,
                         void (*serveFunc)(Customer*, int, int, void*),
                         void* serveContext,
                         void (*logFunc)(const SwitchResult&, int, void*) = nullptr,
                         void* logContext = nullptr) const;
};

#endif
