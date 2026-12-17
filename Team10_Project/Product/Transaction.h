#pragma once
#include "Customer.h"

class Transaction {
private:
    int TransactionNo;

    int id;
    CustomerType type;
    int check_in_time;
    CustomerCart* cart;
    int num_items;
    CustomerStatus status;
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

    Transaction(int transactionNo, Customer* c);
    ~Transaction();

    int getTransactionNo() const;
    int getCustomerID() const;
    int getCounterID() const;
    int getFinishTime() const;

    CustomerCart* getCart() const;
    double getBill() const;
};

class TransactionStack {
private:
    Transaction* top;

public:
    int count;

    TransactionStack();
    ~TransactionStack();

    void push(int transactionNo, Customer* customer);
    void pop();
    bool isEmpty() const;
    Transaction* peek() const;
};