#pragma once
#include "Customer.h"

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

public:
    RegularCounterQueue();
    ~RegularCounterQueue();

    bool isEmpty() const;
    int size() const;

    void enqueue(Customer* c);
    void dequeue();
    Customer* front() const;
    Customer* rear() const;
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
    void enqueue(Customer* c, int priority);
    void dequeue();
    Customer* peek() const;
    int peekPriority() const;
};

class RegularCounter {
private:
	int open_time;
	int break_time;
	int break_duration;
	RegularCounterQueue* queue = nullptr;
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


