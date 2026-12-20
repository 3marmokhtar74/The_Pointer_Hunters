#pragma once
#include "Customer.h"
using namespace std;

class Transaction {
private:
    int TransactionNo;

    int id;
    CustomerType type;
    int check_in_time;
    int num_items;
    string status;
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
    string statusToString(CustomerStatus status);

    int getTransactionNo() const;
    int getCustomerID() const;
    int getCounterID() const;
    int getFinishTime() const;
    string getStatus() const;
    void setStatus(string value);
    double getBill() const;
    int getCheckInTime() const;
    int getWaitingTime() const;
    int getServiceTime() const;
    int getNumItems() const;
};

class TransactionList {
private:
    Transaction* head;   
    Transaction* tail;   
    int count;

public:
    TransactionList();
    ~TransactionList();

    void push_back(int transactionNo, Customer* customer);  
    void pop_back();                                        
    bool isEmpty() const;
    int size() const;
    Transaction* get_head() const;
    Transaction* get_tail() const;
};