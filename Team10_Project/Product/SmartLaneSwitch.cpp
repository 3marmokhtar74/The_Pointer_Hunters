#include "SmartLaneSwitch.h"
#include "Counter.h"
#include "Customer.h"

void DistanceTable::clear() {
    if (distances != nullptr) {
        for (int i = 0; i < numCounters; i++) {
            delete[] distances[i];
            distances[i] = nullptr;
        }
        delete[] distances;
        distances = nullptr;
    }
    numCounters = 0;
}

DistanceTable::DistanceTable(int n) {
    if (n > 0) {
        this->numCounters = n;
        this->distances = new int*[n];
        for (int i = 0; i < n; i++) {
            this->distances[i] = new int[n];
            for (int j = 0; j < n; j++) {
                this->distances[i][j] = 0;
            }
        }
    } else {
        this->numCounters = 0;
        this->distances = nullptr;
    }
}

DistanceTable::~DistanceTable() {
    clear();
}

int DistanceTable::size() const {
    return numCounters;
}

void DistanceTable::setDistance(int fromIndex, int toIndex, int dist) {
    if (fromIndex < 0 || fromIndex >= numCounters || toIndex < 0 || toIndex >= numCounters) {
        return;
    }
    if (dist < 0) {
        dist = 0;
    }
    distances[fromIndex][toIndex] = dist;
}

int DistanceTable::getDistance(int fromIndex, int toIndex) const {
    if (fromIndex < 0 || fromIndex >= numCounters || toIndex < 0 || toIndex >= numCounters) {
        return 0;
    }
    return distances[fromIndex][toIndex];
}

void DistanceTable::loadFromStream(istream& in) {
    for (int i = 0; i < numCounters; i++) {
        for (int j = 0; j < numCounters; j++) {
            int d = 0;
            if (in >> d) {
                setDistance(i, j, d);
            }
        }
    }
}

void DistanceTable::display(ostream& out) const {
    out << "Distance Table (" << numCounters << "x" << numCounters << "):\n";
    for (int i = 0; i < numCounters; i++) {
        for (int j = 0; j < numCounters; j++) {
            out << distances[i][j];
            if (j + 1 < numCounters) {
                out << " ";
            }
        }
        out << "\n";
    }
}

SwitchResult::SwitchResult() {
    this->switched = false;
    this->customerId = -1;
    this->fromCounterIdx = -1;
    this->toCounterIdx = -1;
    this->walkingTime = 0;
}

SmartLaneSwitcher::SmartLaneSwitcher(int threshold) {
    if (threshold >= 0) {
        this->switchThreshold = threshold;
    } else {
        this->switchThreshold = 5;
    }
}

int SmartLaneSwitcher::getThreshold() const {
    return switchThreshold;
}

void SmartLaneSwitcher::setThreshold(int threshold) {
    if (threshold >= 0) {
        this->switchThreshold = threshold;
    }
}

bool SmartLaneSwitcher::isEligible(int currentTime, int checkInTime) const {
    return (currentTime - checkInTime) > switchThreshold;
}

int SmartLaneSwitcher::findNearestAvailableCounter(const int* regState,
                                                   Customer* const* regCurrent,
                                                   int regCount,
                                                   ExpressCounter** expressCounters,
                                                   const int* expState,
                                                   int expCount,
                                                   const DistanceTable& table,
                                                   int fromIndex) const {
    // 1. Check Standard (Regular) counters first (preferred to keep Express counters free)
    int bestReg = -1;
    int bestRegDist = 0;
    for (int i = 0; i < regCount; i++) {
        if (i == fromIndex) {
            continue;
        }
        if (regState != nullptr && regCurrent != nullptr &&
            regState[i] == 1 && regCurrent[i] == nullptr) {
            int d = table.getDistance(fromIndex, i);
            if (bestReg == -1 || d < bestRegDist) {
                bestReg = i;
                bestRegDist = d;
            }
        }
    }
    if (bestReg != -1) {
        return bestReg;
    }

    // 2. If no Standard counter is free, check open idle Express counters
    int bestExp = -1;
    int bestExpDist = 0;
    for (int i = 0; i < expCount; i++) {
        int globalIdx = regCount + i;
        if (expressCounters != nullptr && expressCounters[i] != nullptr &&
            expState != nullptr && expState[i] == 1 &&
            expressCounters[i]->get_customerToServe() == nullptr) {
            int d = table.getDistance(fromIndex, globalIdx);
            if (bestExp == -1 || d < bestExpDist) {
                bestExp = globalIdx;
                bestExpDist = d;
            }
        }
    }
    return bestExp;
}

void SmartLaneSwitcher::trySwitchCustomerCallback(Customer* cust, void* ctxPtr) {
    SwitchContext* ctx = static_cast<SwitchContext*>(ctxPtr);
    if (ctx == nullptr || cust == nullptr) {
        return;
    }
    if (cust->get_status() != waiting || cust->get_type() != R) {
        return;
    }
    if (!ctx->switcher->isEligible(ctx->currentTime, cust->get_check_in_time())) {
        return;
    }

    int targetIdx = ctx->switcher->findNearestAvailableCounter(ctx->regState,
                                                               ctx->regCurrent,
                                                               ctx->regCount,
                                                               ctx->expressCounters,
                                                               ctx->expState,
                                                               ctx->expCount,
                                                               *ctx->table,
                                                               ctx->fromQueueIdx);
    if (targetIdx == -1) {
        return;
    }

    RegularCounterQueue* q = ctx->regularCounters[ctx->fromQueueIdx]->get_queue();
    if (q == nullptr || !q->removeById(cust->get_id())) {
        return;
    }

    int walkDist = ctx->table->getDistance(ctx->fromQueueIdx, targetIdx);
    if (targetIdx < ctx->regCount) {
        ctx->regCurrent[targetIdx] = cust;
        cust->set_counter_index(targetIdx);
    } else {
        int expIdx = targetIdx - ctx->regCount;
        ctx->expressCounters[expIdx]->set_customerToServe(cust);
        cust->set_counter_index(-2);
    }

    if (ctx->serveFunc != nullptr) {
        // Adding walkDist to start time ensures WT includes walking time and FT = CT + WT + ST
        ctx->serveFunc(cust, ctx->currentTime + walkDist, targetIdx, ctx->serveContext);
    }
    ctx->switchedCount++;
}

int SmartLaneSwitcher::processSwitching(RegularCounter** regularCounters,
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
                                        void* serveContext) const {
    if (!expressQueue.isEmpty() || regularCounters == nullptr) {
        return 0;
    }

    int totalSwitched = 0;
    for (int i = 0; i < regCount; i++) {
        if (regularCounters[i] == nullptr) {
            continue;
        }
        RegularCounterQueue* q = regularCounters[i]->get_queue();
        if (q == nullptr || q->isEmpty()) {
            continue;
        }

        SwitchContext ctx;
        ctx.switcher = this;
        ctx.regularCounters = regularCounters;
        ctx.regCount = regCount;
        ctx.regState = regState;
        ctx.regCurrent = regCurrent;
        ctx.expressCounters = expressCounters;
        ctx.expCount = expCount;
        ctx.expState = expState;
        ctx.table = &table;
        ctx.fromQueueIdx = i;
        ctx.currentTime = currentTime;
        ctx.serveFunc = serveFunc;
        ctx.serveContext = serveContext;
        ctx.switchedCount = 0;

        q->traverse(trySwitchCustomerCallback, &ctx);
        totalSwitched += ctx.switchedCount;
    }
    return totalSwitched;
}
