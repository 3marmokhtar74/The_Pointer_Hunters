#include "SmartLaneSwitch.h"
#include "Counter.h"
#include "Customer.h"
#include <fstream>
#include <string>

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

bool DistanceTable::loadOptionalDistanceTable(const string& filename, int eventsCount, DistanceTable& table) {
    ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    int n = 0, pay = 0, bag = 0, pe = 0, ps = 0;
    if (!(in >> n >> pay >> bag >> pe >> ps) || n <= 0 || n != table.size()) {
        return false;
    }

    // Skip N counter lines
    for (int i = 0; i < n; i++) {
        string ctype;
        int ot = 0, ba = 0, bd = 0;
        if (!(in >> ctype >> ot >> ba >> bd)) {
            return false;
        }
    }

    int autoE = 0, numProducts = 0;
    if (!(in >> autoE >> numProducts) || numProducts < 0) {
        return false;
    }

    // Skip P product lines
    for (int i = 0; i < numProducts; i++) {
        int pid = 0, price = 0, stock = 0;
        string name, cat;
        if (!(in >> pid >> name >> cat >> price >> stock)) {
            return false;
        }
    }

    int m = 0;
    if (!(in >> m) || m < 0) {
        return false;
    }
    int toSkip = (eventsCount >= 0) ? eventsCount : m;

    // Consume remainder of the EVENTS line, then skip M non-empty event lines
    string line;
    getline(in, line);

    int skippedEvents = 0;
    while (skippedEvents < toSkip && getline(in, line)) {
        if (line.find_first_not_of(" \t\r\n") != string::npos) {
            skippedEvents++;
        }
    }
    if (skippedEvents < toSkip) {
        return false;
    }

    // Read N x N integers for the distance table
    int totalNeeded = n * n;
    int valuesRead = 0;
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            int d = 0;
            if (in >> d) {
                table.setDistance(r, c, d);
                valuesRead++;
            } else {
                r = n;
                break;
            }
        }
    }
    return valuesRead == totalNeeded;
}

SwitchResult::SwitchResult() {
    this->switched = false;
    this->customerId = -1;
    this->fromCounterNum = -1;
    this->fromIsExpress = false;
    this->toCounterNum = -1;
    this->toIsExpress = false;
    this->walkingTime = 0;
    this->totalWaitingTime = 0;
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
                                                   const int* regTableIdx,
                                                   Customer* const* regCurrent,
                                                   int regCount,
                                                   ExpressCounter** expressCounters,
                                                   const int* expState,
                                                   const int* expTableIdx,
                                                   int expCount,
                                                   const DistanceTable& table,
                                                   int fromTableIdx) const {
    // 1. Check Standard (Regular) counters first (keeps Express counters free for Express customers)
    int bestReg = -1;
    int bestRegDist = 0;
    for (int i = 0; i < regCount; i++) {
        int candTableIdx = (regTableIdx != nullptr) ? regTableIdx[i] : i;
        if (candTableIdx == fromTableIdx) {
            continue;
        }
        if (regState != nullptr && regCurrent != nullptr &&
            regState[i] == 1 && regCurrent[i] == nullptr) {
            int d = table.getDistance(fromTableIdx, candTableIdx);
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
        int candTableIdx = (expTableIdx != nullptr) ? expTableIdx[i] : (regCount + i);
        if (candTableIdx == fromTableIdx) {
            continue;
        }
        if (expressCounters != nullptr && expressCounters[i] != nullptr &&
            expState != nullptr && expState[i] == 1 &&
            expressCounters[i]->get_customerToServe() == nullptr) {
            int d = table.getDistance(fromTableIdx, candTableIdx);
            if (bestExp == -1 || d < bestExpDist) {
                bestExp = regCount + i;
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

    int fromTableIdx = (ctx->regTableIdx != nullptr) ? ctx->regTableIdx[ctx->fromQueueIdx] : ctx->fromQueueIdx;
    int targetIdx = ctx->switcher->findNearestAvailableCounter(ctx->regState,
                                                               ctx->regTableIdx,
                                                               ctx->regCurrent,
                                                               ctx->regCount,
                                                               ctx->expressCounters,
                                                               ctx->expState,
                                                               ctx->expTableIdx,
                                                               ctx->expCount,
                                                               *ctx->table,
                                                               fromTableIdx);
    if (targetIdx == -1) {
        return;
    }

    RegularCounterQueue* q = ctx->regularCounters[ctx->fromQueueIdx]->get_queue();
    if (q == nullptr || !q->removeById(cust->get_id())) {
        return;
    }

    int toTableIdx = 0;
    int toCounterNum = 0;
    bool toIsExpress = false;

    if (targetIdx < ctx->regCount) {
        toTableIdx = (ctx->regTableIdx != nullptr) ? ctx->regTableIdx[targetIdx] : targetIdx;
        toCounterNum = targetIdx + 1;
        toIsExpress = false;
        ctx->regCurrent[targetIdx] = cust;
        cust->set_counter_index(targetIdx);
    } else {
        int expIdx = targetIdx - ctx->regCount;
        toTableIdx = (ctx->expTableIdx != nullptr) ? ctx->expTableIdx[expIdx] : targetIdx;
        toCounterNum = expIdx + 1;
        toIsExpress = true;
        ctx->expressCounters[expIdx]->set_customerToServe(cust);
        cust->set_counter_index(-2);
    }

    int walkDist = ctx->table->getDistance(fromTableIdx, toTableIdx);
    if (ctx->serveFunc != nullptr) {
        // Adding walkDist to start time ensures WT includes walking time and FT = CT + WT + ST
        ctx->serveFunc(cust, ctx->currentTime + walkDist, targetIdx, ctx->serveContext);
    }

    if (ctx->logFunc != nullptr) {
        SwitchResult res;
        res.switched = true;
        res.customerId = cust->get_id();
        res.fromCounterNum = ctx->fromQueueIdx + 1;
        res.fromIsExpress = false;
        res.toCounterNum = toCounterNum;
        res.toIsExpress = toIsExpress;
        res.walkingTime = walkDist;
        res.totalWaitingTime = cust->get_waiting_time();
        ctx->logFunc(res, ctx->currentTime, ctx->logContext);
    }

    ctx->switchedCount++;
}

int SmartLaneSwitcher::processSwitching(RegularCounter** regularCounters,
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
                                        void (*logFunc)(const SwitchResult&, int, void*),
                                        void* logContext) const {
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
        ctx.regTableIdx = regTableIdx;
        ctx.regCurrent = regCurrent;
        ctx.expressCounters = expressCounters;
        ctx.expCount = expCount;
        ctx.expState = expState;
        ctx.expTableIdx = expTableIdx;
        ctx.table = &table;
        ctx.fromQueueIdx = i;
        ctx.currentTime = currentTime;
        ctx.serveFunc = serveFunc;
        ctx.serveContext = serveContext;
        ctx.logFunc = logFunc;
        ctx.logContext = logContext;
        ctx.switchedCount = 0;

        q->traverse(trySwitchCustomerCallback, &ctx);
        totalSwitched += ctx.switchedCount;
    }
    return totalSwitched;
}
