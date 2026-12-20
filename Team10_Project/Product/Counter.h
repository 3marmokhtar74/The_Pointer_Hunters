#pragma once
#include <iostream>
#include "Customer.h"
using namespace std;

class R_Counter {
private:
    Customer* customer;
public:
    R_Counter* next;
    R_Counter(Customer* c);
    Customer* get_customer();
};

class RegularCounterQueue {
private:
    R_Counter* list;
    void displayReverse(R_Counter* node, ostream& out, bool& first) const;
    void traverseReverse(R_Counter* node, void (*visit)(Customer*, void*), void* context) const;

public:
    RegularCounterQueue();
    ~RegularCounterQueue();

    bool isEmpty() const;
    int size() const;

    void enqueue(Customer* c);
    void dequeue();
    Customer* front() const;
    Customer* rear() const;

    // Encapsulated operations for Interactive Mode, GUI, & Smart Lane Switching (no R_Counter* exposed)
    bool removeById(int customerId);
    void traverse(void (*visit)(Customer*, void*), void* context) const;
    void traverseInOrder(void (*visit)(Customer*, void*), void* context) const;
    void displayTo(ostream& out) const;
};

class PriorityNode {
private:
    Customer* customer;
    int priority;
public:
    PriorityNode* next;
    PriorityNode(Customer* c, int prio);
    Customer* get_customer();
    int get_priority();
};

class PriorityQueue {
private:
    PriorityNode* head;
public:
    PriorityQueue();
    ~PriorityQueue();
    bool isEmpty() const;
    int size() const;
    void enqueue(Customer* c, int priority);
    void dequeue();
    Customer* peek() const;
    int peekPriority() const;
    bool removeById(int customerId);

    // Encapsulated operations for Interactive Mode & GUI (no PriorityNode* exposed)
    void traverse(void (*visit)(Customer*, void*), void* context) const;
    void displayTo(ostream& out) const;
};

class RegularCounter {
private:
    int open_time;
    int break_time;
    int break_duration;
    RegularCounterQueue* queue;
public:
    RegularCounter(int open, int break_t, int break_d);
    ~RegularCounter();
    int get_open_time() const;
    int get_break_time() const;
    int get_break_duration() const;
    RegularCounterQueue* get_queue();
};

class ExpressCounter {
private:
    int open_time;
    int break_time;
    int break_duration;
    Customer* customerToServe;
public:
    ExpressCounter(int open, int break_t, int break_d);
    ~ExpressCounter();
    int get_open_time() const;
    int get_break_time() const;
    int get_break_duration() const;
    Customer* get_customerToServe();
    void set_customerToServe(Customer* c);
};