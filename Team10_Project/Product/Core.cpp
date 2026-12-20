#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>

#include "Product.h"
#include "Counter.h"
#include "Customer.h"
#include "CustomerCart.h"
#include "Operation.h"
#include "Transaction.h"
#include "SortedProducts.h"
#include "InteractiveMode.h"
#include "SmartLaneSwitch.h"
#include "GUI.h"

using namespace std;

// Functions Headers
void Sorting(char key, char order, SortReport& report, ProductList& prodList, int time);
void QuickSort(itemsToSort** arr, int low, int high, char order);
void auto_escalate(Customers& customers, RegularCounter** regularCounters, int regCountersCount, PriorityQueue& expressQueue, int timer, int autoe, int& AutoEscalated);
bool hasActiveCustomers(Customers& customers);
void startServing(Customer* c, int timer, int counterNo, int PAY, int BAG);
void assign_customers(Customers& customers, RegularCounter** regularCounters, int regCountersCount, ExpressCounter** expressCounters, int expCountersCount, PriorityQueue& expressQueue, Customer** regCurrent, int* regState, int* expState, int timer, int PAY, int BAG, int& rejectedUnits);

void printLowStockAdapter(int lowLimit, ostream& out, void* ctx) {
    ProductList* prodList = static_cast<ProductList*>(ctx);
    if (prodList == nullptr) {
        out << "(none)";
        return;
    }
    int size = prodList->Size();
    if (size <= 0) {
        out << "(none)";
        return;
    }
    itemsToSort** arr = new itemsToSort * [size];
    prodList->ArrayTransform(arr, size);

    bool anyLow = false;
    for (int i = 0; i < size; i++) {
        if (arr[i] == nullptr) {
            continue;
        }
        Product* prod = arr[i]->get_product();
        if (prod != nullptr && prod->get_stock() <= lowLimit) {
            if (anyLow) {
                out << ", ";
            }
            out << prod->get_ID() << " " << prod->get_name() << " (" << prod->get_stock() << ")";
            if (prod->get_stock() == 0) {
                out << " [OUT]";
            }
            anyLow = true;
        }
    }
    delete[] arr;

    if (!anyLow) {
        out << "(none)";
    }
}

struct SwitchServeContext {
    int pay;
    int bag;
    int* rejectedUnits;
};

void switchServeAdapter(Customer* c, int effectiveTime, int counterNo, void* ctx) {
    SwitchServeContext* sctx = static_cast<SwitchServeContext*>(ctx);
    if (sctx == nullptr || c == nullptr) {
        return;
    }
    startServing(c, effectiveTime, counterNo, sctx->pay, sctx->bag);
    if (sctx->rejectedUnits != nullptr) {
        *(sctx->rejectedUnits) += c->get_rejected_units();
    }
}

struct SimulationEngine {
    ifstream file;
    string inputFileName;
    OperationQueue operations;
    ProductList products;
    Customers customers;
    PriorityQueue expressQueue;
    TransactionList transactions;
    SortReport sortReport;

    int NoOfCounters;
    int PAY;
    int BAG;
    int PE;
    int PS;
    int AutoE;
    int NoOfProducts;
    int EVENTS;
    int AutoEscalated;

    RegularCounter** regularCounters;
    ExpressCounter** expressCounter;
    int regCounters;
    int expCounters;

    int* regState;
    int* regServed;
    int* regBreakEnd;
    Customer** regCurrent;
    int* expState;
    int* expServed;
    int* expBreakEnd;

    int rejectedUnits;
    int NoOfTransactions;
    int Revenue;
    int RCustomers;
    int ECustomers;
    int Left;
    int nextTransactionNo;
    int doneCount;
    int timer;

    char op;
    char type;
    int TS;

    bool switchModeEnabled;
    bool hasDistanceTable;
    DistanceTable* distanceTable;
    SmartLaneSwitcher switcher;
    int switchedCount;
    bool fatalError;
    int lowStockLimit;

    SimulationEngine()
        : NoOfCounters(0), PAY(0), BAG(0), PE(0), PS(0), AutoE(0), NoOfProducts(0),
          EVENTS(0), AutoEscalated(0),
          regularCounters(nullptr), expressCounter(nullptr), regCounters(0), expCounters(0),
          regState(nullptr), regServed(nullptr), regBreakEnd(nullptr), regCurrent(nullptr),
          expState(nullptr), expServed(nullptr), expBreakEnd(nullptr),
          rejectedUnits(0), NoOfTransactions(0), Revenue(0), RCustomers(0), ECustomers(0),
          Left(0), nextTransactionNo(1), doneCount(0), timer(-1),
          op('/'), type('/'), TS(0),
          switchModeEnabled(false), hasDistanceTable(false), distanceTable(nullptr),
          switcher(5), switchedCount(0), fatalError(false), lowStockLimit(10) {}

    ~SimulationEngine() {
        cleanup();
    }

    void cleanup() {
        if (file.is_open()) {
            file.close();
        }
        if (regularCounters != nullptr) {
            for (int i = 0; i < regCounters; i++) {
                delete regularCounters[i];
            }
            delete[] regularCounters;
            regularCounters = nullptr;
        }
        if (expressCounter != nullptr) {
            for (int i = 0; i < expCounters; i++) {
                delete expressCounter[i];
            }
            delete[] expressCounter;
            expressCounter = nullptr;
        }
        delete[] regState;    regState = nullptr;
        delete[] regServed;   regServed = nullptr;
        delete[] regBreakEnd; regBreakEnd = nullptr;
        delete[] regCurrent;  regCurrent = nullptr;
        delete[] expState;    expState = nullptr;
        delete[] expServed;   expServed = nullptr;
        delete[] expBreakEnd; expBreakEnd = nullptr;
        delete distanceTable; distanceTable = nullptr;
    }

    bool loadInput(const string& filename, bool enableSwitchMode) {
        inputFileName = filename;
        switchModeEnabled = enableSwitchMode;
        file.open(filename.c_str());
        if (!file.is_open()) {
            return false;
        }

        file >> NoOfCounters >> PAY >> BAG >> PE >> PS;
        regularCounters = new RegularCounter * [NoOfCounters];
        expressCounter = new ExpressCounter * [NoOfCounters];
        for (int i = 0; i < NoOfCounters; i++) {
            regularCounters[i] = nullptr;
            expressCounter[i] = nullptr;
        }
        for (int i = 0; i < NoOfCounters; i++) {
            string counterType;
            int openTime, breakTime, breakDuration;
            file >> counterType >> openTime >> breakTime >> breakDuration;
            if (counterType == "S") {
                regularCounters[regCounters] = new RegularCounter(openTime, breakTime, breakDuration);
                regCounters++;
            }
            else if (counterType == "E") {
                expressCounter[expCounters] = new ExpressCounter(openTime, breakTime, breakDuration);
                expCounters++;
            }
        }
        file >> AutoE >> NoOfProducts;
        for (int i = 0; i < NoOfProducts; i++) {
            int id, price, stock;
            string name, category;
            file >> id >> name >> category >> price >> stock;
            products.Add(id, name, category, price, stock);
        }

        regState = new int[NoOfCounters]();
        regServed = new int[NoOfCounters]();
        regBreakEnd = new int[NoOfCounters]();
        regCurrent = new Customer * [NoOfCounters]();
        expState = new int[NoOfCounters]();
        expServed = new int[NoOfCounters]();
        expBreakEnd = new int[NoOfCounters]();

        int threshold = 5;
        if (AutoE > 2) {
            threshold = AutoE / 2;
        }
        if (threshold < 1) {
            threshold = 1;
        }
        switcher.setThreshold(threshold);

        file >> EVENTS;
        if (switchModeEnabled) {
            int totalCounters = regCounters + expCounters;
            if (totalCounters > 0) {
                distanceTable = new DistanceTable(totalCounters);
                for (int i = 0; i < totalCounters; ++i) {
                    for (int j = 0; j < totalCounters; ++j) {
                        int distance = (i > j) ? i - j : j - i;
                        distanceTable->setDistance(i, j, distance);
                    }
                }
                hasDistanceTable = true;
                operations.enqueue("[t= 0]", "SMART SWITCH ENABLED (generated counter distances)");
            }
        }
        if (EVENTS > 0) {
            file >> op;
            if (op == 'C') {
                file >> type;
            }
            file >> TS;
        }
        return true;
    }

    void tryLoadDistanceTableAfterEvents() {
        if (!switchModeEnabled || hasDistanceTable || !file.is_open()) {
            return;
        }
        int totalCounters = regCounters + expCounters;
        if (totalCounters <= 0) {
            return;
        }
        int peekVal = 0;
        if (file >> peekVal) {
            distanceTable = new DistanceTable(totalCounters);
            distanceTable->setDistance(0, 0, peekVal);
            for (int j = 1; j < totalCounters; j++) {
                int d = 0;
                if (file >> d) {
                    distanceTable->setDistance(0, j, d);
                }
            }
            for (int i = 1; i < totalCounters; i++) {
                for (int j = 0; j < totalCounters; j++) {
                    int d = 0;
                    if (file >> d) {
                        distanceTable->setDistance(i, j, d);
                    }
                }
            }
            hasDistanceTable = true;
            operations.enqueue("[t= " + to_string(timer) + "]",
                "SMART SWITCH ENABLED (threshold=" + to_string(switcher.getThreshold()) + ")");
        }
        else {
            operations.enqueue("[t= " + to_string(timer) + "]",
                "SMART SWITCH WARNING: no distance table found at end of input file");
        }
        file.close();
    }

    bool isFinished() const {
        if (fatalError) return true;
        return (EVENTS <= 0 && !hasActiveCustomers(const_cast<Customers&>(customers)));
    }

    void step() {
        if (isFinished()) return;

        timer++;

        // 1. Finish the services whose Finish Time == timer
        for (int i = 0; i < regCounters; i++) {
            Customer* c = regCurrent[i];
            if (regState[i] == 1 && c != nullptr && c->get_finish_time() == timer) {
                c->mark_done();
                transactions.push_back(nextTransactionNo++, c);
                NoOfTransactions++;
                doneCount++;
                Revenue += static_cast<int>(transactions.get_tail()->getBill());
                regCurrent[i] = nullptr;
                regServed[i]++;
                if (regServed[i] >= regularCounters[i]->get_break_time()) {
                    regState[i] = 2;
                    regBreakEnd[i] = timer + regularCounters[i]->get_break_duration();
                    regServed[i] = 0;
                }
            }
        }
        for (int i = 0; i < expCounters; i++) {
            Customer* c = expressCounter[i]->get_customerToServe();
            if (expState[i] == 1 && c != nullptr && c->get_finish_time() == timer) {
                c->mark_done();
                transactions.push_back(nextTransactionNo++, c);
                NoOfTransactions++;
                doneCount++;
                Revenue += static_cast<int>(transactions.get_tail()->getBill());
                expressCounter[i]->set_customerToServe(nullptr);
                expServed[i]++;
                if (expServed[i] >= expressCounter[i]->get_break_time()) {
                    expState[i] = 2;
                    expBreakEnd[i] = timer + expressCounter[i]->get_break_duration();
                    expServed[i] = 0;
                }
            }
        }

        // 2. End breaks whose end time == timer, and open counters whose Open Time == timer
        for (int i = 0; i < regCounters; i++) {
            if (regState[i] == 2 && regBreakEnd[i] == timer) { regState[i] = 1; }
            else if (regState[i] == 0 && regularCounters[i]->get_open_time() == timer) { regState[i] = 1; }
        }
        for (int i = 0; i < expCounters; i++) {
            if (expState[i] == 2 && expBreakEnd[i] == timer) { expState[i] = 1; }
            else if (expState[i] == 0 && expressCounter[i]->get_open_time() == timer) { expState[i] = 1; }
        }

        // 3. Execute all events whose timestamp == timer
        while (EVENTS > 0 && TS == timer) {
            switch (op) {
            case 'A': {
                int id, price, stock;
                string name, category;
                file >> id >> name >> category >> price >> stock;
                bool added = products.Add(id, name, category, price, stock);
                operations.enqueue("[t= " + to_string(TS) + "]", "ADD " + to_string(id) + " " + name + " -> " + (added ? "OK" : "Rejected; invalid price or stock value"));
                break;
            }
            case 'C': {
                int customerID, numItems;
                file >> customerID >> numItems;
                if (type == 'R') {
                    CustomerCart* cart = new CustomerCart();
                    for (int j = 0; j < numItems; j++) {
                        int productID, quantity;
                        file >> productID >> quantity;
                        Product* product = products.Find(productID);
                        if (product != nullptr) {
                            cart->Push(product, quantity);
                        }
                    }
                    Customer* customer = new Customer(customerID, R, TS, cart, numItems);
                    customers.push_front(customer);
                    RCustomers++;
                }
                else if (type == 'E') {
                    CustomerCart* cart = new CustomerCart();
                    for (int j = 0; j < numItems; j++) {
                        int productID, quantity;
                        file >> productID >> quantity;
                        Product* product = products.Find(productID);
                        if (product != nullptr) {
                            cart->Push(product, quantity);
                        }
                    }
                    Customer* customer = new Customer(customerID, E, TS, cart, numItems);
                    customers.push_front(customer);
                    ECustomers++;
                }
                break;
            }
            case 'D': {
                int productID;
                file >> productID;
                bool removed = products.Remove(productID);
                operations.enqueue("[t= " + to_string(TS) + "]", "REMOVE " + to_string(productID) + " -> " + (removed ? "OK" : "Rejected; invalid product ID"));
                break;
            }
            case 'F': {
                int productID;
                file >> productID;
                Product* foundProd = products.Find(productID);
                operations.enqueue("[t= " + to_string(TS) + "]", "FIND " + to_string(productID) + " -> " + (foundProd ? "Found" : "Not Found"));
                break;
            }
            case 'G': {
                string productName;
                file >> productName;
                Product* gotProd = products.Get(productName);
                operations.enqueue("[t= " + to_string(TS) + "]", "GET " + productName + " -> " + (gotProd ? "Got" : "Not Got"));
                break;
            }
            case 'L': {
                int customerID;
                file >> customerID;
                Customer* c = customers.find(customerID);
                if (c != nullptr && c->get_status() == waiting) {
                    int idx = c->get_counter_index();
                    // Remove the queue's non-owning pointer before deleting the customer.
                    if (idx == -2) {
                        expressQueue.removeById(customerID);
                    }
                    else if (idx >= 0 && idx < regCounters && regularCounters[idx] != nullptr) {
                        regularCounters[idx]->get_queue()->removeById(customerID);
                    }
                    if (customers.remove(customerID)) Left++;
                }
                break;
            }
            case 'M': {
                int productID, price, stock;
                file >> productID >> price >> stock;
                Product* prod = products.Find(productID);
                if (prod != nullptr) {
                    int oldPrice = prod->get_price();
                    int oldStock = prod->get_stock();
                    bool priceUpdated = prod->set_price(price);
                    bool stockUpdated = prod->set_stock(stock);
                    if (!priceUpdated) {
                        prod->set_stock(oldStock);
                        operations.enqueue("[t= " + to_string(TS) + "]", "UPDATE " + to_string(productID) + " -> Rejected; invalid price");
                    }
                    else if (!stockUpdated) {
                        prod->set_price(oldPrice);
                        operations.enqueue("[t= " + to_string(TS) + "]", "UPDATE " + to_string(productID) + " -> Rejected; invalid stock value");
                    }
                    else {
                        operations.enqueue("[t= " + to_string(TS) + "]", "UPDATE " + to_string(productID) + " -> OK");
                    }
                }
                else {
                    operations.enqueue("[t= " + to_string(TS) + "]", "UPDATE " + to_string(productID) + " -> Rejected; product not found");
                }
                break;
            }
            case 'O': {
                char key, order;
                file >> key >> order;
                if (key != 'P' && key != 'S') { break; }
                Sorting(key, order, sortReport, products, TS);
                break;
            }
            case 'R': {
                int productID, stock;
                file >> productID >> stock;
                Product* prod = products.Find(productID);
                if (prod) {
                    bool updated = prod->set_stock(prod->get_stock() + stock);
                    operations.enqueue("[t= " + to_string(TS) + "]", "RESTOCK " + to_string(productID) + " +" + to_string(stock) + " -> " + (updated ? "OK" : "Rejected; invalid stock value"));
                }
                else {
                    operations.enqueue("[t= " + to_string(TS) + "]", "RESTOCK " + to_string(productID) + " +" + to_string(stock) + " -> Rejected; product not found");
                }
                break;
            }
            case 'U': {
                int customerID;
                file >> customerID;
                Customer* c = customers.find(customerID);
                if (c != nullptr && c->get_type() == R && c->get_status() == waiting) {
                    int idx = c->get_counter_index();
                    if (idx >= 0 && idx < regCounters && regularCounters[idx] != nullptr) {
                        RegularCounterQueue* q = regularCounters[idx]->get_queue();
                        if (q != nullptr && !q->isEmpty()) {
                            RegularCounterQueue temp;
                            bool found = false;
                            while (!q->isEmpty()) {
                                Customer* front = q->front();
                                q->dequeue();
                                if (!found && front->get_id() == customerID) {
                                    found = true;
                                }
                                else {
                                    temp.enqueue(front);
                                }
                            }
                            while (!temp.isEmpty()) {
                                Customer* front = temp.front();
                                temp.dequeue();
                                q->enqueue(front);
                            }
                            if (found) {
                                c->set_counter_index(-2);
                                expressQueue.enqueue(c, c->get_priority_score());
                            }
                        }
                    }
                }
                break;
            }
            case 'Z': {
                Transaction* curr = transactions.get_tail();
                bool undoneAny = false;
                while (curr != nullptr) {
                    if (curr->getStatus() == "Ok" || curr->getStatus() == "Done") {
                        Revenue -= static_cast<int>(curr->getBill());
                        curr->setStatus("Undone");
                        operations.enqueue(
                            "[t= " + to_string(TS) + "]",
                            "UNDO T" + to_string(curr->getTransactionNo())
                        );
                        undoneAny = true;
                        break;
                    }
                    curr = curr->prev;
                }
                if (!undoneAny) {
                    operations.enqueue("[t= " + to_string(TS) + "]", "UNDO -> Ignored (empty history)");
                }
                break;
            }
            default: {
                cout << "An unidentified operation has been logged with no prior clear instruction for it" << endl;
                fatalError = true;
                return;
            }
            }
            EVENTS--;
            if (EVENTS > 0) {
                file >> op;
                if (op == 'C') {
                    file >> type;
                }
                file >> TS;
            }
            else {
                TS = -1;
                file.close();
            }
        }

        // 4. Automatically escalate waiting Regular customers whose waiting time exceeds AutoE
        auto_escalate(customers, regularCounters, regCounters, expressQueue, timer, AutoE, AutoEscalated);

        // 5. Bonus 2: Smart Lane Switching (when Switch mode is enabled & distance table is loaded)
        if (switchModeEnabled && hasDistanceTable && distanceTable != nullptr) {
            SwitchServeContext sctx;
            sctx.pay = PAY;
            sctx.bag = BAG;
            sctx.rejectedUnits = &rejectedUnits;
            int newlySwitched = switcher.processSwitching(
                regularCounters, regCounters, regState, regCurrent,
                expressCounter, expCounters, expState,
                expressQueue, *distanceTable, timer,
                switchServeAdapter, &sctx);
            if (newlySwitched > 0) {
                switchedCount += newlySwitched;
                operations.enqueue("[t= " + to_string(timer) + "]",
                    "SMART SWITCH: moved " + to_string(newlySwitched) + " customer(s) to nearest free counter");
            }
        }

        // 6. Assign available counters to waiting customers (Express first, then Regular)
        assign_customers(customers, regularCounters, regCounters, expressCounter, expCounters,
            expressQueue, regCurrent, regState, expState, timer, PAY, BAG, rejectedUnits);
    }

    void writeOutput(const string& outputPath) {
        float AvgWait = 0.0f, AvgService = 0.0f, AutoEscalatedPercent = 0.0f;
        if (RCustomers > 0) {
            AutoEscalatedPercent = (static_cast<float>(AutoEscalated) / RCustomers) * 100.0f;
        }

        ofstream outputFile(outputPath.c_str());
        if (!outputFile.is_open()) {
            return;
        }

        outputFile << left
            << setw(5) << "FT"
            << setw(5) << "ID"
            << setw(5) << "CT"
            << setw(5) << "WT"
            << setw(5) << "ST"
            << setw(8) << "ITEMS"
            << setw(8) << "TOTAL"
            << setw(10) << "STATUS" << '\n';

        Transaction* curr = transactions.get_head();
        while (curr != nullptr) {
            outputFile << left
                << setw(5) << curr->getFinishTime()
                << setw(5) << curr->getCustomerID()
                << setw(5) << curr->getCheckInTime()
                << setw(5) << curr->getWaitingTime()
                << setw(5) << curr->getServiceTime()
                << setw(8) << curr->getNumItems()
                << setw(8) << curr->getBill()
                << setw(10) << curr->getStatus()
                << '\n';
            curr = curr->next;
        }

        outputFile << "\n--- Operations Log ---\n";
        while (!operations.isEmpty()) {
            string timestamp = operations.FrontOpTime();
            outputFile << left << setw(8) << timestamp << " ";
            string opLine = operations.FrontOpLine();
            outputFile << opLine << '\n';
            operations.dequeue();
        }

        while (!sortReport.IsEmpty()) {
            SortedProducts* sortedProducts = sortReport.Front();
            int time = sortedProducts->get_timestamp();
            string order = sortedProducts->get_order();
            string key = sortedProducts->get_key();
            string** sortedItems = sortedProducts->get_sortedItems();
            int size = sortedProducts->get_size();
            outputFile << "\n--- Sort Report (t=" << time << "): " << key << ", " << order << " ---\n";
            for (int i = 0; i < size; i++) {
                outputFile << left
                    << setw(8) << sortedItems[i][0]
                    << setw(15) << sortedItems[i][1]
                    << setw(10) << sortedItems[i][2]
                    << setw(10) << sortedItems[i][3] << '\n';
            }
            sortReport.Dequeue();
        }

        int totalCustomers = RCustomers + ECustomers;
        int served = NoOfTransactions;
        int unserved = totalCustomers - served - Left;
        int counters = regCounters + expCounters;
        int undone = 0;
        double totalWait = 0.0, totalService = 0.0;
        Transaction* statTransaction = transactions.get_head();
        while (statTransaction != nullptr) {
            totalWait += statTransaction->getWaitingTime();
            totalService += statTransaction->getServiceTime();
            if (statTransaction->getStatus() == "Undone") undone++;
            statTransaction = statTransaction->next;
        }
        if (served > 0) {
            AvgWait = static_cast<float>(totalWait / served);
            AvgService = static_cast<float>(totalService / served);
        }

        outputFile << "\n--- Statistics ---\n";
        outputFile << "Customers: " << totalCustomers << "( " << RCustomers << " Regular Customers, " << ECustomers << " Express Customers )" << '\n';
        outputFile << "Auto Escalated Customers Percent: " << AutoEscalatedPercent << "%" << '\n';
        outputFile << "Served: " << served << ", Unserved: " << unserved
            << ", Left: " << Left << '\n';
        outputFile << "Counters: " << counters << "( " << regCounters << " Regular Counters, " << expCounters << " Express Counters )" << '\n';
        outputFile << "Avg Wait = " << AvgWait << ", Avg Service = " << AvgService << '\n';
        outputFile << "Transactions: " << NoOfTransactions << ", Undone: " << undone
            << ", Revenue: " << Revenue << '\n';
        outputFile << "Rejected units: " << rejectedUnits << '\n';
        if (switchModeEnabled) {
            outputFile << "Smart Lane Switches: " << switchedCount
                << " (threshold=" << switcher.getThreshold() << ")" << '\n';
        }

        // List products that ended with zero stock
        int pSize = products.Size();
        if (pSize > 0) {
            itemsToSort** arr = new itemsToSort * [pSize];
            products.ArrayTransform(arr, pSize);
            bool anyZero = false;
            outputFile << "Zero stock products: ";
            for (int i = 0; i < pSize; i++) {
                if (arr[i] != nullptr && arr[i]->get_product() != nullptr &&
                    arr[i]->get_product()->get_stock() == 0) {
                    if (anyZero) outputFile << ", ";
                    outputFile << arr[i]->get_product()->get_ID() << " " << arr[i]->get_product()->get_name();
                    anyZero = true;
                }
            }
            if (!anyZero) outputFile << "(none)";
            outputFile << '\n';
            delete[] arr;
        }

        outputFile.close();
    }
};

// Adapters connecting SimulationEngine directly to the GUI without copying any data
static void guiStepAdapter(void* ctx) {
    SimulationEngine* sim = static_cast<SimulationEngine*>(ctx);
    if (sim != nullptr) sim->step();
}

static bool guiIsFinishedAdapter(void* ctx) {
    SimulationEngine* sim = static_cast<SimulationEngine*>(ctx);
    return (sim == nullptr) || sim->isFinished();
}

static void guiFillViewAdapter(void* ctx, GuiView& view) {
    SimulationEngine* sim = static_cast<SimulationEngine*>(ctx);
    view.currentTime = (sim->timer < 0) ? 0 : sim->timer;
    view.revenue = sim->Revenue;
    view.doneCount = sim->doneCount;
    view.totalTransactions = sim->NoOfTransactions;
    view.leftCount = sim->Left;
    view.rejectedUnits = sim->rejectedUnits;
    view.switchedCount = sim->switchedCount;
    view.lowStockLimit = sim->lowStockLimit;
    view.switchModeEnabled = sim->switchModeEnabled;
    view.simulationFinished = sim->isFinished();
    view.regularCounters = sim->regularCounters;
    view.regCount = sim->regCounters;
    view.regState = sim->regState;
    view.regBreakEnd = sim->regBreakEnd;
    view.regCurrent = sim->regCurrent;
    view.expressCounters = sim->expressCounter;
    view.expCount = sim->expCounters;
    view.expState = sim->expState;
    view.expBreakEnd = sim->expBreakEnd;
    view.expressQueue = &sim->expressQueue;
    view.products = &sim->products;
    view.transactions = &sim->transactions;
}

int main() {
    cout << "========================================\n";
    cout << "   Supermarket Rush — CIE 205 (Team 10)\n";
    cout << "========================================\n";
    cout << "Select Run Mode:\n";
    cout << "  1. Silent Console Mode\n";
    cout << "  2. Interactive Console Mode (step-by-step)\n";
    cout << "  3. Smart Lane Switch Mode (Silent)\n";
    cout << "  4. Smart Lane Switch Mode (Interactive)\n";
    cout << "  5. GUI Mode (Windows GDI+)\n";
    cout << "  6. GUI Mode + Smart Lane Switch (Windows GDI+)\n";
    cout << "Choice (1-6, default 1): ";

    int choice = 1;
    string choiceLine;
    if (getline(cin, choiceLine) && !choiceLine.empty()) {
        int parsed = choiceLine[0] - '0';
        if (parsed >= 1 && parsed <= 6) {
            choice = parsed;
        }
    }

    string inputFile = "input3.txt";
    cout << "Input file name (press Enter for input3.txt): ";
    string fileLine;
    if (getline(cin, fileLine) && !fileLine.empty()) {
        inputFile = fileLine;
    }

    bool enableSwitch = (choice == 3 || choice == 4 || choice == 6);
    bool useGui = (choice == 5 || choice == 6);
    bool useInteractive = (choice == 2 || choice == 4);

    SimulationEngine sim;
    if (!sim.loadInput(inputFile, enableSwitch)) {
        cout << "Unable to open file: " << inputFile << endl;
        return 1;
    }

    if (useGui) {
        GuiCallbacks callbacks;
        callbacks.engineContext = &sim;
        callbacks.stepFunc = guiStepAdapter;
        callbacks.isFinishedFunc = guiIsFinishedAdapter;
        callbacks.fillViewFunc = guiFillViewAdapter;

        if (!runSimulationGUI(callbacks, inputFile)) {
            // Fallback on non-Windows environments so output.txt is still produced
            while (!sim.isFinished()) {
                sim.step();
            }
        }
    }
    else {
        InteractiveConsole console(sim.lowStockLimit);
        console.setMode(useInteractive ? INTERACTIVE_MODE : SILENT_MODE);

        while (!sim.isFinished()) {
            sim.step();
            console.onTimeStepEnd(sim.regularCounters, sim.regCounters, sim.regState, sim.regBreakEnd, sim.regCurrent,
                sim.expressCounter, sim.expCounters, sim.expState, sim.expBreakEnd,
                sim.expressQueue, sim.timer, sim.doneCount, sim.NoOfTransactions,
                printLowStockAdapter, &sim.products);
        }
    }

    sim.writeOutput("output.txt");
    cout << "Simulation finished at t=" << (sim.timer < 0 ? 0 : sim.timer)
         << ". Output written to output.txt" << endl;
    if (enableSwitch) {
        cout << "Smart Lane Switches performed: " << sim.switchedCount << endl;
    }
    return 0;
}

void auto_escalate(Customers& customers, RegularCounter** regularCounters, int regCountersCount, PriorityQueue& expressQueue, int timer, int autoe, int& AutoEscalated) {
    Customer* cur = customers.get_head();
    while (cur != nullptr) {
        if (cur->get_status() == waiting && cur->get_type() == R) {
            int waited = timer - cur->get_check_in_time();
            int idx = cur->get_counter_index();
            if (waited > autoe && idx >= 0 && idx < regCountersCount && regularCounters[idx] != nullptr) {
                RegularCounterQueue* q = regularCounters[idx]->get_queue();
                if (q != nullptr && !q->isEmpty()) {
                    RegularCounterQueue temp;
                    bool found = false;
                    while (!q->isEmpty()) {
                        Customer* front = q->front();
                        q->dequeue();
                        if (!found && front->get_id() == cur->get_id()) {
                            found = true;
                        }
                        else {
                            temp.enqueue(front);
                        }
                    }
                    while (!temp.isEmpty()) {
                        Customer* front = temp.front();
                        temp.dequeue();
                        q->enqueue(front);
                    }
                    if (found) {
                        cur->set_counter_index(-2);
                        expressQueue.enqueue(cur, cur->get_priority_score());
                        AutoEscalated++;
                    }
                }
            }
        }
        cur = cur->next;
    }
}

bool hasActiveCustomers(Customers& customers) {
    Customer* cur = customers.get_head();
    while (cur != nullptr) {
        if (cur->get_status() == waiting || cur->get_status() == in_service) return true;
        cur = cur->next;
    }
    return false;
}

void Sorting(char key, char order, SortReport& report, ProductList& prodList, int time) {
    int size = prodList.Size();
    itemsToSort** ToSort = new itemsToSort * [size];
    prodList.ArrayTransform(ToSort, size);
    if (key == 'P') {
        // Quick Sort
        QuickSort(ToSort, 0, size - 1, order);
    }
    else {
        // Insertion Sort
        if (order == 'A') {
            for (int i = 1; i < size; i++) {
                itemsToSort* val = ToSort[i];
                int idx = i;
                for (int j = i - 1; j >= 0; j--) {
                    if (val->get_product()->get_stock() >= ToSort[j]->get_product()->get_stock()) {
                        break;
                    }
                    ToSort[j + 1] = ToSort[j];
                    idx--;
                }
                ToSort[idx] = val;
            }
        }
        else {
            for (int i = 1; i < size; i++) {
                itemsToSort* val = ToSort[i];
                int idx = i;
                for (int j = i - 1; j >= 0; j--) {
                    if (val->get_product()->get_stock() <= ToSort[j]->get_product()->get_stock()) {
                        break;
                    }
                    ToSort[j + 1] = ToSort[j];
                    idx--;
                }
                ToSort[idx] = val;
            }
        }
    }
    SortedProducts* sortedProducts = new SortedProducts(ToSort, size, time, key, order);
    report.Enqueue(sortedProducts);
}

void QuickSort(itemsToSort** arr, int low, int high, char order) {
    if (order == 'A') {
        if (low >= high) { return; }

        int pivot = arr[high]->get_product()->get_price();
        int i = -1;

        for (int j = low; j < high; j++) {
            if (i == -1 && arr[j]->get_product()->get_price() >= pivot) {
                i = j;
            }
            else if (i != -1 && arr[j]->get_product()->get_price() <= pivot) {
                itemsToSort* temp = arr[i];
                arr[i] = arr[j];
                arr[j] = temp;
                i++;
            }
        }
        if (i == -1) { i = high; }
        itemsToSort* temp = arr[i];
        arr[i] = arr[high];
        arr[high] = temp;

        QuickSort(arr, low, i - 1, order);
        QuickSort(arr, i + 1, high, order);
    }
    else {
        if (low >= high) { return; }
        int pivot = arr[high]->get_product()->get_price();
        int i = -1;
        for (int j = low; j < high; j++) {
            if (i == -1 && arr[j]->get_product()->get_price() <= pivot) {
                i = j;
            }
            else if (i != -1 && arr[j]->get_product()->get_price() >= pivot) {
                itemsToSort* temp = arr[i];
                arr[i] = arr[j];
                arr[j] = temp;
                i++;
            }
        }
        if (i == -1) { i = high; }
        itemsToSort* temp = arr[i];
        arr[i] = arr[high];
        arr[high] = temp;
        QuickSort(arr, low, i - 1, order);
        QuickSort(arr, i + 1, high, order);
    }
}

void startServing(Customer* c, int timer, int counterNo, int PAY, int BAG) {
    int accepted = 0, rejected = 0, bill = 0;
    Cart* item = c->get_cart()->Top();
    while (item != nullptr) {
        Product* prod = item->get_product();
        int want = item->get_quantity();
        int take = want;
        if (take > prod->get_stock()) take = prod->get_stock();
        if (take < 0) take = 0;
        prod->set_stock(prod->get_stock() - take);
        accepted += take;
        rejected += want - take;
        bill += take * prod->get_price();
        item = item->next;
    }
    int service = PAY + BAG * accepted;
    if (service < 1) service = 1;
    c->start_service(timer, counterNo, accepted, rejected, bill, service);
}

void assign_customers(Customers& customers, RegularCounter** regularCounters, int regCountersCount, ExpressCounter** expressCounters, int expCountersCount, PriorityQueue& expressQueue, Customer** regCurrent, int* regState, int* expState, int timer, int PAY, int BAG, int& rejectedUnits) {
    Customer* c = customers.get_head();
    while (c != nullptr) {
        if (c->get_status() == waiting && c->get_counter_index() == -1) {
            if ((c->get_type() == E && expCountersCount > 0) || regCountersCount == 0) {
                expressQueue.enqueue(c, c->get_priority_score());
                c->set_counter_index(-2);
            }
            else {
                int best = 0;
                for (int i = 1; i < regCountersCount; i++) {
                    if (regularCounters[i]->get_queue()->size() < regularCounters[best]->get_queue()->size())
                        best = i;
                }
                regularCounters[best]->get_queue()->enqueue(c);
                c->set_counter_index(best);
            }
        }
        c = c->next;
    }

    // express counters
    for (int i = 0; i < expCountersCount; i++) {
        if (expState[i] != 1) continue;
        if (expressCounters[i]->get_customerToServe() != nullptr) continue;
        while (!expressQueue.isEmpty() && expressQueue.peek()->get_status() != waiting)
            expressQueue.dequeue();
        if (expressQueue.isEmpty()) break;
        Customer* cust = expressQueue.peek();
        expressQueue.dequeue();
        expressCounters[i]->set_customerToServe(cust);
        startServing(cust, timer, regCountersCount + i, PAY, BAG);
        rejectedUnits += cust->get_rejected_units();
    }

    // regular counters
    for (int i = 0; i < regCountersCount; i++) {
        if (regState[i] != 1 || regCurrent[i] != nullptr) continue;
        RegularCounterQueue* q = regularCounters[i]->get_queue();
        while (!q->isEmpty() && q->front()->get_status() != waiting) q->dequeue();
        if (q->isEmpty()) continue;
        Customer* cust = q->front();
        q->dequeue();
        regCurrent[i] = cust;
        startServing(cust, timer, i, PAY, BAG);
        rejectedUnits += cust->get_rejected_units();
    }
}