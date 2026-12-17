#pragma once
#include <iostream>
#include "CustomerCart.h"
using namespace std;

enum CustomerType { R, E };
enum CustomerStatus { waiting, in_service, done, left_store, unserved };

class Customer
{
private:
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
    Customer* prev;
    Customer* next;
    Customer(int i, CustomerType t, int ct, CustomerCart* c, int items);
    ~Customer();
    int get_id() const;
    CustomerType get_type() const;
    int get_check_in_time() const;
    CustomerCart* get_cart() const;
    int get_num_items() const;
    CustomerStatus get_status() const;
	int get_start_time() const;
    int get_waiting_time() const;
    int get_service_time() const;
    int get_finish_time() const;
    int get_accepted_items() const;
    int get_rejected_units() const;
    int get_bill_total() const;
    int get_counter_index() const;
    bool is_undone();
    void start_service(int now, int counter_no, int accepted, int rejected, int bill, int st);
    void set_bill_total(int total);
    void set_accepted_items(int accepted);
    void set_rejected_units(int rejected);
    void set_counter_index(int index);
    void mark_done();
    void mark_left();
    void mark_unserved(int rejected);
    void mark_undone();
    int get_priority_score() const;
};

class Customers {
private:
    Customer* head;
    Customer* tail;
public:
    Customers();
    ~Customers();
    Customer* get_head();
    bool isEmpty() const;
    void push_front(Customer* item);
    void push_back(Customer* item);
    bool pop_front();
    bool pop_back();
    bool remove(int id);
    Customer* find(int id) const;
};

