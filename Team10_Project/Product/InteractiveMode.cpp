#include "InteractiveMode.h"
#include "Counter.h"
#include "Customer.h"

InteractiveConsole::InteractiveConsole(int lowLimit) {
    this->mode = SILENT_MODE;
    if (lowLimit >= 0) {
        this->lowStockLimit = lowLimit;
    } else {
        this->lowStockLimit = 10;
    }
}

RunMode InteractiveConsole::getMode() const {
    return mode;
}

bool InteractiveConsole::isInteractive() const {
    return mode == INTERACTIVE_MODE;
}

void InteractiveConsole::setMode(RunMode newMode) {
    this->mode = newMode;
}

int InteractiveConsole::getLowStockLimit() const {
    return lowStockLimit;
}

void InteractiveConsole::setLowStockLimit(int limit) {
    if (limit >= 0) {
        this->lowStockLimit = limit;
    }
}

RunMode InteractiveConsole::askRunMode(istream& in, ostream& out) {
    int choice = 0;
    while (true) {
        out << "Select Simulation Mode:\n";
        out << "1. Silent Mode (run simulation and write output file only)\n";
        out << "2. Interactive Mode (show snapshot at each timestep)\n";
        out << "Enter your choice (1 or 2): ";

        if (!(in >> choice)) {
            if (in.eof()) {
                mode = SILENT_MODE;
                return mode;
            }
            in.clear();
            in.ignore(10000, '\n');
            out << "Invalid input. Please enter 1 or 2.\n";
            continue;
        }
        in.ignore(10000, '\n');

        if (choice == 1) {
            mode = SILENT_MODE;
            break;
        } else if (choice == 2) {
            mode = INTERACTIVE_MODE;
            break;
        } else {
            out << "Invalid choice. Please enter 1 or 2.\n";
        }
    }
    return mode;
}

void InteractiveConsole::printSnapshot(RegularCounter** regularCounters,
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
                                       void (*printLowStock)(int, ostream&, void*),
                                       void* catalogueContext,
                                       ostream& out) const {
    out << "======== Timestep " << currentTime << " ========\n";

    // 1. Express counters status
    for (int i = 0; i < expCount; i++) {
        out << "Counter E" << (i + 1) << " (Express): ";
        if (expressCounters == nullptr || expressCounters[i] == nullptr) {
            out << "unavailable\n";
            continue;
        }
        Customer* curCust = expressCounters[i]->get_customerToServe();
        if (expState != nullptr && expState[i] == 0) {
            out << "not open yet (opens at t=" << expressCounters[i]->get_open_time() << ")";
        } else if (expState != nullptr && expState[i] == 2) {
            out << "on break until t=" << expBreakEnd[i];
        } else if (curCust != nullptr) {
            out << "busy with customer " << curCust->get_id()
                << " until t=" << curCust->get_finish_time();
        } else {
            out << "free";
        }
        out << "   Queue: (shared Express queue)\n";
    }

    // 2. Standard (Regular) counters status + encapsulated queue display
    for (int i = 0; i < regCount; i++) {
        out << "Counter S" << (i + 1) << " (Standard): ";
        if (regularCounters == nullptr || regularCounters[i] == nullptr) {
            out << "unavailable\n";
            continue;
        }
        Customer* curCust = nullptr;
        if (regCurrent != nullptr) {
            curCust = regCurrent[i];
        }

        if (regState != nullptr && regState[i] == 0) {
            out << "not open yet (opens at t=" << regularCounters[i]->get_open_time() << ")";
        } else if (regState != nullptr && regState[i] == 2) {
            out << "on break until t=" << regBreakEnd[i];
        } else if (curCust != nullptr) {
            out << "busy with customer " << curCust->get_id()
                << " until t=" << curCust->get_finish_time();
        } else {
            out << "free";
        }

        out << "   Queue: ";
        RegularCounterQueue* q = regularCounters[i]->get_queue();
        if (q != nullptr) {
            q->displayTo(out);
        } else {
            out << "(empty)";
        }
        out << "\n";
    }

    // 3. Waiting Express customers in priority order (printed by PriorityQueue)
    out << "Waiting Express: ";
    expressQueue.displayTo(out);
    out << "\n";

    // 4. In-Service customers
    out << "In-Service: ";
    bool anyInService = false;
    for (int i = 0; i < expCount; i++) {
        if (expressCounters != nullptr && expressCounters[i] != nullptr) {
            Customer* curCust = expressCounters[i]->get_customerToServe();
            if (curCust != nullptr) {
                out << "[" << curCust->get_id() << " -> E" << (i + 1) << "] ";
                anyInService = true;
            }
        }
    }
    for (int i = 0; i < regCount; i++) {
        if (regCurrent != nullptr && regCurrent[i] != nullptr) {
            out << "[" << regCurrent[i]->get_id() << " -> S" << (i + 1) << "] ";
            anyInService = true;
        }
    }
    if (!anyInService) {
        out << "(none)";
    }
    out << "\n";

    // 5. Done customers count and Transaction history size
    out << "Done so far: " << doneCount << "   Transactions: " << transactionCount << "\n";

    // 6. Low/zero stock products (printed directly by catalogue callback without copying)
    out << "Low stock: ";
    if (printLowStock != nullptr) {
        printLowStock(lowStockLimit, out, catalogueContext);
    } else {
        out << "(none)";
    }
    out << "\n";
}

void InteractiveConsole::waitForNextOrFinish(istream& in, ostream& out) {
    if (mode != INTERACTIVE_MODE) {
        return;
    }
    out << "-- Press Enter for next step, or type 'f' to finish in Silent Mode -- ";
    string line;
    if (!getline(in, line)) {
        mode = SILENT_MODE;
        return;
    }
    if (line == "f" || line == "F" || line == "finish" || line == "FINISH") {
        mode = SILENT_MODE;
        out << "Switching to Silent Mode to complete the simulation...\n";
    }
}

void InteractiveConsole::onTimeStepEnd(RegularCounter** regularCounters,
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
                                       void (*printLowStock)(int, ostream&, void*),
                                       void* catalogueContext,
                                       istream& in,
                                       ostream& out) {
    if (mode != INTERACTIVE_MODE) {
        return;
    }
    printSnapshot(regularCounters, regCount, regState, regBreakEnd, regCurrent,
                  expressCounters, expCount, expState, expBreakEnd,
                  expressQueue, currentTime, doneCount, transactionCount,
                  printLowStock, catalogueContext, out);
    waitForNextOrFinish(in, out);
}
