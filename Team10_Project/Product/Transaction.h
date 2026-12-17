#pragma once
#include "Customer.h"

class Transaction {
private:
    int TransactionNo;

    int id;
    CustomerType type;
    int check_in_time;
    int num_items;
    std::string status;
    int start_time;
    int waiting_time;
    int service_time;
    int finish_time;
    int accepted_items;
    int rejected_units;
    int bill_total;
    int counter_index;
    bool undone;

public:
    Transaction* next;
    Transaction* prev;

    Transaction(int transactionNo, Customer* c);
    ~Transaction();

	std::string statusToString(CustomerStatus status);

    int getTransactionNo() const;
    int getCustomerID() const;
    int getCounterID() const;
    int getFinishTime() const;

    double getBill() const;
};

class TransactionList {
private:
    Transaction* head;   // oldest transaction
    Transaction* tail;   // most recent transaction (the one Undo cancels)
    int count;

public:
    TransactionList();
    ~TransactionList();

    void push_back(int transactionNo, Customer* customer);  // O(1)
    void pop_back();                                        // O(1) - undo
    bool isEmpty() const;
    int size() const;
    Transaction* get_head() const;   // oldest, traverse with ->next
    Transaction* get_tail() const;   // newest, traverse with ->prev
};