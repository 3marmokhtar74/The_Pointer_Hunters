#ifndef SMART_LANE_SWITCH_H
#define SMART_LANE_SWITCH_H

#include <iostream>
using namespace std;

class RegularCounter;
class ExpressCounter;
class PriorityQueue;
class Customer;

// 2D dynamic array storing walking distances between every pair of counters.
// Index convention matching Core.cpp:
//   0 .. regCount - 1              -> Regular (Standard) counters
//   regCount .. regCount+expCount-1 -> Express counters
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
};

struct SwitchResult {
    bool switched;
    int customerId;
    int fromCounterIdx;
    int toCounterIdx;
    int walkingTime;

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
        Customer** regCurrent;
        ExpressCounter** expressCounters;
        int expCount;
        const int* expState;
        const DistanceTable* table;
        int fromQueueIdx;
        int currentTime;
        void (*serveFunc)(Customer*, int, int, void*);
        void* serveContext;
        int switchedCount;
    };

    static void trySwitchCustomerCallback(Customer* cust, void* ctxPtr);

public:
    SmartLaneSwitcher(int threshold = 5);

    int getThreshold() const;
    void setThreshold(int threshold);

    bool isEligible(int currentTime, int checkInTime) const;

    // Returns counter index in [0 .. regCount + expCount - 1], or -1 if none free.
    // Prefers free Standard counters before free Express counters, then smallest distance.
    int findNearestAvailableCounter(const int* regState,
                                    Customer* const* regCurrent,
                                    int regCount,
                                    ExpressCounter** expressCounters,
                                    const int* expState,
                                    int expCount,
                                    const DistanceTable& table,
                                    int fromIndex) const;

    // Scans all Regular queues via encapsulated traverse() and switches eligible customers.
    int processSwitching(RegularCounter** regularCounters,
                         int regCount,
                         const int* regState,
                         Customer** regCurrent,
                         ExpressCounter** expressCounters,
                         int expCount,
                         const int* expState,
                         const PriorityQueue& expressQueue,
                         const DistanceTable& table,
                         int currentTime,
                         void (*serveFunc)(Customer*, int, int, void*),
                         void* serveContext) const;
};

#endif
