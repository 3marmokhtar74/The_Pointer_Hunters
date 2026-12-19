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
using namespace std;

//Functions Headers
void Sorting(char key, char order, SortReport& report, ProductList& prodList, int time);
void QuickSort(itemsToSort** arr, int low, int high, char order);
void auto_escalate(Customers& customers, RegularCounter** regularCounters, int regCountersCount, PriorityQueue& expressQueue, int timer, int autoe);
void assign_customers(Customers& customers, RegularCounter** regularCounters, int regCountersCount, ExpressCounter** expressCounters, int expCountersCount, PriorityQueue& expressQueue, Customer** regCurrent, int* regState, int* expState, int timer, int PAY, int BAG);
void startServing(Customer* c, int timer, int counterNo, int PAY, int BAG);

// Zero-copy low/zero stock callback for Interactive Console Mode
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
    itemsToSort** arr = new itemsToSort*[size];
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
            // Note: Uses Product::get_ID() and Product::get_name() matching get_price()/get_stock() style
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
};

void switchServeAdapter(Customer* c, int effectiveTime, int counterNo, void* ctx) {
    SwitchServeContext* sctx = static_cast<SwitchServeContext*>(ctx);
    if (sctx == nullptr || c == nullptr) {
        return;
    }
    startServing(c, effectiveTime, counterNo, sctx->pay, sctx->bag);
}

void switchLogAdapter(const SwitchResult& res, int timer, void* ctx) {
    OperationQueue* ops = static_cast<OperationQueue*>(ctx);
    if (ops == nullptr || !res.switched) {
        return;
    }
    string fromLabel = string(res.fromIsExpress ? "E" : "S") + to_string(res.fromCounterNum);
    string toLabel = string(res.toIsExpress ? "E" : "S") + to_string(res.toCounterNum);
    ops->enqueue("[t= " + to_string(timer) + "]",
                 "SWITCH cust " + to_string(res.customerId) + ": " + fromLabel + " -> " + toLabel +
                 " (walk=" + to_string(res.walkingTime) + ", WT=" + to_string(res.totalWaitingTime) + ")");
}

int main() {
    InteractiveConsole console(10);
    console.askRunMode();

    ifstream file("input3.txt");
    string line;
    OperationQueue operations;
    ProductList products;
    Customers customers;
    PriorityQueue expressQueue;
    TransactionList transactions;
    SortReport sortReport;
    if (file.is_open())
    {
        int NoOfCounters, PAY, BAG, PE, PS, AutoE, regConunters = 0, expCounters = 0, NoOfProducts, EVENTS;
        file >> NoOfCounters >> PAY >> BAG >> PE >> PS;
        RegularCounter** regularCounters = new RegularCounter * [NoOfCounters];
        ExpressCounter** expressCounter = new ExpressCounter * [NoOfCounters];
        int* regTableIdx = new int[NoOfCounters]();
        int* expTableIdx = new int[NoOfCounters]();
        for (int i = 0; i < NoOfCounters; i++) {
            regularCounters[i] = nullptr;
            expressCounter[i] = nullptr;
        }
        for (int i = 0; i < NoOfCounters; i++) {
            string counterType;
            int openTime, breakTime, breakDuration;
            file >> counterType >> openTime >> breakTime >> breakDuration;
            if (counterType == "S") {
                regularCounters[regConunters] = new RegularCounter(openTime, breakTime, breakDuration);
                regTableIdx[regConunters] = i;
                regConunters++;
            }
            else if (counterType == "E") {
                expressCounter[expCounters] = new ExpressCounter(openTime, breakTime, breakDuration);
                expTableIdx[expCounters] = i;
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
        int timer = -1;
        // Per-counter runtime state (0 = closed, 1 = open, 2 = on break)
        int* regState = new int[NoOfCounters]();
        int* regServed = new int[NoOfCounters]();
        int* regBreakEnd = new int[NoOfCounters]();
        Customer** regCurrent = new Customer * [NoOfCounters]();   // customer in service (nullptr = idle)
        int* expState = new int[NoOfCounters]();
        int* expServed = new int[NoOfCounters]();
        int* expBreakEnd = new int[NoOfCounters]();
        int nextTransactionNo = 1;
        int doneCount = 0;
        int transactionCount = 0;

        DistanceTable distTable(NoOfCounters);
        int switchThreshold = 5;
        if (AutoE > 2) {
            switchThreshold = AutoE / 2;
        }
        SmartLaneSwitcher laneSwitcher(switchThreshold);

        file >> EVENTS;
        bool hasDistanceTable = DistanceTable::loadOptionalDistanceTable("input3.txt", EVENTS, distTable);
        if (hasDistanceTable) {
            cout << "Smart Lane Switching: ENABLED (threshold = " << switchThreshold << ")\n";
        }
        char op = '/';
        char type = '/';
        int TS = 0;
        if (EVENTS > 0) {
            file >> op;
            if (op == 'C') {
                file >> type;
            }
            file >> TS;
        }
        while (EVENTS > 0 || timer < 10000) {
            if (EVENTS == 0) {
                bool active = false;
                for (Customer* c = customers.get_head(); c != nullptr; c = c->next)
                    if (c->get_status() == waiting || c->get_status() == in_service) { active = true; break; }
                if (!active) break;
            }
            timer++;
            // 1. Finish the services whose Finish Time = t: create their transactions and free their counters. Start the break of a counter that has reached its Break After.
            for (int i = 0; i < regConunters; i++) {
                Customer* c = regCurrent[i];
                if (regState[i] == 1 && c != nullptr && c->get_finish_time() == timer) {
                    c->mark_done();
                    doneCount++;
                    transactions.push_back(nextTransactionNo++, c);
                    transactionCount++;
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
                    doneCount++;
                    transactions.push_back(nextTransactionNo++, c);
                    transactionCount++;
                    expressCounter[i]->set_customerToServe(nullptr);
                    expServed[i]++;
                    if (expServed[i] >= expressCounter[i]->get_break_time()) {
                        expState[i] = 2;
                        expBreakEnd[i] = timer + expressCounter[i]->get_break_duration();
                        expServed[i] = 0;
                    }
                }
            }
            //2. End the breaks whose end time = t, and open the counters whose Open Time = t.
            for (int i = 0; i < regConunters; i++) {
                if (regState[i] == 2 && regBreakEnd[i] == timer) { regState[i] = 1; }
                else if (regState[i] == 0 && regularCounters[i]->get_open_time() == timer) { regState[i] = 1; }
            }
            for (int i = 0; i < expCounters; i++) {
                if (expState[i] == 2 && expBreakEnd[i] == timer) { expState[i] = 1; }
                else if (expState[i] == 0 && expressCounter[i]->get_open_time() == timer) { expState[i] = 1; }
            }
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
                    customers.remove(customerID);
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
                    break;
                }
                case 'Z': {
                    transactions.pop_back();
                    if (transactionCount > 0) {
                        transactionCount--;
                    }
                    operations.enqueue("[t= " + to_string(TS) + "]", "Z");
                    break;
                }
                default: {
                    cout << "An unindentified operation has been logged with no prior clear instruction for it" << endl;
                    return 0;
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
                else { TS = 0; }
            }

            auto_escalate(customers, regularCounters, regConunters, expressQueue, timer, AutoE);

            // Bonus 3: Smart Lane Switching runs BEFORE assign_customers so a long-waiting
            // customer gets a newly freed counter before a brand-new arrival takes it,
            // while still honoring Express priority (both queued and newly arrived Express customers).
            if (hasDistanceTable) {
                bool anyExpressWaiting = !expressQueue.isEmpty();
                if (!anyExpressWaiting) {
                    for (Customer* c = customers.get_head(); c != nullptr; c = c->next) {
                        if (c->get_status() == waiting && c->get_type() == E) {
                            anyExpressWaiting = true;
                            break;
                        }
                    }
                }
                if (!anyExpressWaiting) {
                    SwitchServeContext sctx;
                    sctx.pay = PAY;
                    sctx.bag = BAG;
                    laneSwitcher.processSwitching(regularCounters, regConunters, regState, regTableIdx, regCurrent,
                                                  expressCounter, expCounters, expState, expTableIdx,
                                                  expressQueue, distTable, timer,
                                                  switchServeAdapter, &sctx,
                                                  switchLogAdapter, &operations);
                }
            }

            // assign the available counters to customers starting with express and deduct the stock
            assign_customers(customers, regularCounters, regConunters, expressCounter, expCounters, expressQueue, regCurrent, regState, expState, timer, PAY, BAG);

            // Bonus 1: Interactive Console Mode snapshot at the end of timestep t
            console.onTimeStepEnd(regularCounters, regConunters, regState, regBreakEnd, regCurrent,
                                  expressCounter, expCounters, expState, expBreakEnd,
                                  expressQueue, timer, doneCount, transactionCount,
                                  printLowStockAdapter, &products);
        }
        file.close();

        ofstream outputFile("output.txt");
        if (outputFile.is_open()) {
            // Note: <iomanip> is included to use setw() for formatting output, setw() sets the width of the next output field, and left aligns the output within that field.
            outputFile << left
                << setw(5) << "FT"
                << setw(5) << "ID"
                << setw(5) << "CT"
                << setw(5) << "WT"
                << setw(5) << "ST"
                << setw(8) << "ITEMS"
                << setw(8) << "TOTAL"
                << setw(10) << "STATUS" << '\n';

            outputFile << string(51, '-') << '\n';

            for (Customer* c = customers.get_head(); c != nullptr; c = c->next) {
                string st = (c->get_status() == done) ? "Done" : (c->get_status() == left_store) ? "Left" : (c->get_status() == unserved) ? "Unserved" : (c->get_status() == in_service) ? "In Service" : "Waiting";
                outputFile << left << setw(5) << c->get_finish_time() << setw(5) << c->get_id() << setw(5) << c->get_check_in_time() << setw(5) << c->get_waiting_time() << setw(5) << c->get_service_time() << setw(8) << c->get_accepted_items() << setw(8) << c->get_bill_total() << setw(10) << st << '\n';
            }

            outputFile << "\n--- Operations Log ---\n";
            while (!operations.isEmpty()) {
                string timestamp = operations.FrontOpTime();
                outputFile << left
                    << setw(8) << timestamp << " ";
                string op = operations.FrontOpLine();
                outputFile << op << '\n';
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

            outputFile.close();
        }
        for (int i = 0; i < regConunters; i++) {
            delete regularCounters[i];
        }
        for (int i = 0; i < expCounters; i++) {
            delete expressCounter[i];
        }
        delete[] regularCounters;
        delete[] expressCounter;
        delete[] regTableIdx;
        delete[] expTableIdx;
        delete[] regState;
        delete[] regServed;
        delete[] regBreakEnd;
        delete[] regCurrent;
        delete[] expState;
        delete[] expServed;
        delete[] expBreakEnd;
    }
    else {
        cout << "Unable to open file" << endl;
    }
    return 0;
}

void auto_escalate(Customers& customers, RegularCounter** regularCounters, int regCountersCount, PriorityQueue& expressQueue, int timer, int autoe) {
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
                        cur->set_counter_index(-1);
                        expressQueue.enqueue(cur, cur->get_priority_score());
                    }
                }
            }
        }
        cur = cur->next;
    }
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
        //Insertion Sort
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

// assign customers to counters express first and deduct the stock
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

void assign_customers(Customers& customers, RegularCounter** regularCounters, int regCountersCount, ExpressCounter** expressCounters, int expCountersCount, PriorityQueue& expressQueue, Customer** regCurrent, int* regState, int* expState, int timer, int PAY, int BAG) {
    // put the new waiting customers in queues first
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
    }
}
