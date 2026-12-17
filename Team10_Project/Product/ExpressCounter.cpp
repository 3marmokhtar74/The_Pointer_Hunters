#ifndef EXPRESS_COUNTER_CPP
#define EXPRESS_COUNTER_CPP

#include <iostream>
#include <string>
using namespace std;

// Node for the Linked Priority Queue (smaller priority value = served first).
// Stores customer ID (int). If changed to Customer* later, only displayTo() needs data->getId().
struct PriorityNode {
    int data;
    int priority;
    PriorityNode* next;

    PriorityNode(int val, int prio) {
        this->data = val;
        this->priority = prio;
        this->next = nullptr;
    }
};

class PriorityQueue {
private:
    PriorityNode* head;
    int count;

public:
    PriorityQueue() {
        this->head = nullptr;
        this->count = 0;
    }

    ~PriorityQueue() {
        clear();
    }

    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }

    // Inserts a new node keeping the list sorted by priority (smaller number = higher priority)
    void enqueue(int value, int priority) {
        PriorityNode* newNode = new PriorityNode(value, priority);

        if (head == nullptr || priority < head->priority) {
            newNode->next = head;
            head = newNode;
        } else {
            PriorityNode* curr = head;
            while (curr->next != nullptr && curr->next->priority <= priority) {
                curr = curr->next;
            }
            newNode->next = curr->next;
            curr->next = newNode;
        }
        count++;
    }

    int dequeue() {
        if (isEmpty()) {
            return 0;
        }
        PriorityNode* victim = head;
        int value = victim->data;
        head = head->next;
        delete victim;
        count--;
        return value;
    }

    int peek() const {
        if (isEmpty()) {
            return 0;
        }
        return head->data;
    }

    int peekPriority() const {
        if (isEmpty()) {
            return 0;
        }
        return head->priority;
    }

    bool remove(int value) {
        if (isEmpty()) {
            return false;
        }

        if (head->data == value) {
            PriorityNode* victim = head;
            head = head->next;
            delete victim;
            count--;
            return true;
        }

        PriorityNode* prev = head;
        PriorityNode* curr = head->next;
        while (curr != nullptr) {
            if (curr->data == value) {
                prev->next = curr->next;
                delete curr;
                count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    void clear() {
        PriorityNode* curr = head;
        while (curr != nullptr) {
            PriorityNode* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        head = nullptr;
        count = 0;
    }

    // Encapsulated print method (no internal PriorityNode* exposed outside)
    void displayTo(ostream& out) const {
        if (isEmpty()) {
            out << "(none)";
            return;
        }
        out << "[";
        PriorityNode* curr = head;
        while (curr != nullptr) {
            out << curr->data << "(p=" << curr->priority << ")";
            if (curr->next != nullptr) {
                out << ", ";
            }
            curr = curr->next;
        }
        out << "]";
    }

    void display() const {
        displayTo(cout);
        cout << "\n";
    }
};

#endif
