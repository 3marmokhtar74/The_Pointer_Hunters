#include <iostream>
#include "Counter.h"
#include "Customer.h"
using namespace std;

R_Counter::R_Counter(Customer* c) {
    customer = c;
    next = nullptr;
}

Customer* R_Counter::get_customer() {
    return customer;
}

RegularCounterQueue::RegularCounterQueue() {
    list = nullptr;
}

RegularCounterQueue::~RegularCounterQueue() {
    while (!isEmpty()) {
        dequeue();
    }
}

bool RegularCounterQueue::isEmpty() const {
    return list == nullptr;
}

int RegularCounterQueue::size() const {
    int count = 0;
    R_Counter* curr = list;
    while (curr != nullptr) {
        count++;
        curr = curr->next;
    }
    return count;
}

void RegularCounterQueue::enqueue(Customer* c) {
    R_Counter* customerInCounter = new R_Counter(c);
    customerInCounter->next = list;
    list = customerInCounter;
}

void RegularCounterQueue::dequeue() {
    if (isEmpty()) {
        return;
    }
    if (list->next == nullptr) {
        R_Counter* C = list;
        list = nullptr;
        delete C;
        return;
    }
    R_Counter* curr = list;
    while (curr->next->next != nullptr) {
        curr = curr->next;
    }
    R_Counter* C = curr->next;
    curr->next = nullptr;
    delete C;
}

Customer* RegularCounterQueue::front() const {
    if (isEmpty()) {
        return nullptr;
    }
    R_Counter* curr = list;
    while (curr->next != nullptr) {
        curr = curr->next;
    }
    return curr->get_customer();
}

Customer* RegularCounterQueue::rear() const {
    if (isEmpty()) {
        return nullptr;
    }
    return list->get_customer();
}

bool RegularCounterQueue::removeById(int customerId) {
    if (isEmpty()) {
        return false;
    }
    R_Counter* firstCust = list;
    if (firstCust->get_customer() != nullptr && firstCust->get_customer()->get_id() == customerId) {
        list = firstCust->next;
        delete firstCust;
        return true;
    }
    R_Counter* prev = list;
    R_Counter* curr = list->next;
    while (curr != nullptr) {
        if (curr->get_customer() != nullptr && curr->get_customer()->get_id() == customerId) {
            prev->next = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void RegularCounterQueue::traverse(void (*visit)(Customer*, void*), void* context) const {
    if (visit == nullptr) {
        return;
    }
    R_Counter* curr = list;
    while (curr != nullptr) {
        R_Counter* nextNode = curr->next;
        if (curr->get_customer() != nullptr) {
            visit(curr->get_customer(), context);
        }
        curr = nextNode;
    }
}

void RegularCounterQueue::traverseReverse(R_Counter* node, void (*visit)(Customer*, void*), void* context) const {
    if (node == nullptr) {
        return;
    }
    traverseReverse(node->next, visit, context);
    if (node->get_customer() != nullptr) {
        visit(node->get_customer(), context);
    }
}

void RegularCounterQueue::traverseInOrder(void (*visit)(Customer*, void*), void* context) const {
    if (visit == nullptr) {
        return;
    }
    traverseReverse(list, visit, context);
}

void RegularCounterQueue::displayReverse(R_Counter* node, ostream& out, bool& first) const {
    if (node == nullptr) {
        return;
    }
    displayReverse(node->next, out, first);
    Customer* c = node->get_customer();
    if (c != nullptr && c->get_status() == waiting) {
        if (!first) {
            out << ", ";
        }
        out << c->get_id();
        first = false;
    }
}

void RegularCounterQueue::displayTo(ostream& out) const {
    if (isEmpty()) {
        out << "(empty)";
        return;
    }
    out << "[";
    bool first = true;
    displayReverse(list, out, first);
    if (first) {
        out << "empty";
    }
    out << "]";
}

PriorityNode::PriorityNode(Customer* c, int prio) {
    this->customer = c;
    this->priority = prio;
    this->next = nullptr;
}

Customer* PriorityNode::get_customer() {
    return customer;
}

int PriorityNode::get_priority() {
    return priority;
}

PriorityQueue::PriorityQueue() {
    this->head = nullptr;
}

PriorityQueue::~PriorityQueue() {
    PriorityNode* curr = head;
    while (curr != nullptr) {
        PriorityNode* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    head = nullptr;
}

bool PriorityQueue::isEmpty() const {
    return head == nullptr;
}

int PriorityQueue::size() const {
    int count = 0;
    PriorityNode* curr = head;
    while (curr != nullptr) {
        Customer* c = curr->get_customer();
        if (c != nullptr && c->get_status() == waiting) {
            count++;
        }
        curr = curr->next;
    }
    return count;
}

void PriorityQueue::enqueue(Customer* c, int priority) {
    PriorityNode* newNode = new PriorityNode(c, priority);
    if (head == nullptr || priority < head->get_priority()) {
        newNode->next = head;
        head = newNode;
    }
    else {
        PriorityNode* curr = head;
        while (curr->next != nullptr && curr->next->get_priority() <= priority) {
            curr = curr->next;
        }
        newNode->next = curr->next;
        curr->next = newNode;
    }
}

bool PriorityQueue::removeById(int customerId) {
    PriorityNode* prev = nullptr;
    PriorityNode* curr = head;
    while (curr != nullptr) {
        if (curr->get_customer() != nullptr && curr->get_customer()->get_id() == customerId) {
            if (prev != nullptr) prev->next = curr->next;
            else head = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void PriorityQueue::dequeue() {
    if (isEmpty()) {
        return;
    }
    PriorityNode* victim = head;
    head = head->next;
    delete victim;
}

Customer* PriorityQueue::peek() const {
    if (isEmpty()) {
        return nullptr;
    }
    return head->get_customer();
}

int PriorityQueue::peekPriority() const {
    if (isEmpty()) {
        return -1;
    }
    return head->get_priority();
}

void PriorityQueue::traverse(void (*visit)(Customer*, void*), void* context) const {
    if (visit == nullptr) {
        return;
    }
    PriorityNode* curr = head;
    while (curr != nullptr) {
        if (curr->get_customer() != nullptr) {
            visit(curr->get_customer(), context);
        }
        curr = curr->next;
    }
}

void PriorityQueue::displayTo(ostream& out) const {
    if (isEmpty()) {
        out << "(none)";
        return;
    }
    bool first = true;
    PriorityNode* curr = head;
    while (curr != nullptr) {
        Customer* c = curr->get_customer();
        if (c != nullptr && c->get_status() == waiting) {
            if (first) {
                out << "[";
            }
            else {
                out << ", ";
            }
            out << c->get_id() << "(p=" << curr->get_priority() << ")";
            first = false;
        }
        curr = curr->next;
    }
    if (first) {
        out << "(none)";
    }
    else {
        out << "]";
    }
}

RegularCounter::RegularCounter(int open, int break_t, int break_d) {
    open_time = open;
    break_time = break_t;
    break_duration = break_d;
    queue = new RegularCounterQueue();
}

int RegularCounter::get_open_time() const {
    return open_time;
}

int RegularCounter::get_break_time() const {
    return break_time;
}

int RegularCounter::get_break_duration() const {
    return break_duration;
}

RegularCounterQueue* RegularCounter::get_queue() {
    return queue;
}

RegularCounter::~RegularCounter() {
    delete queue;
    queue = nullptr;
}

ExpressCounter::ExpressCounter(int open, int break_t, int break_d) {
    open_time = open;
    break_time = break_t;
    break_duration = break_d;
    customerToServe = nullptr;
}

int ExpressCounter::get_open_time() const {
    return open_time;
}

int ExpressCounter::get_break_time() const {
    return break_time;
}

int ExpressCounter::get_break_duration() const {
    return break_duration;
}

Customer* ExpressCounter::get_customerToServe() {
    return customerToServe;
}

void ExpressCounter::set_customerToServe(Customer* c) {
    customerToServe = c;
}

ExpressCounter::~ExpressCounter() {
    customerToServe = nullptr;
}