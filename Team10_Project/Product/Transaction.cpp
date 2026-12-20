#include <iostream>
#include "Transaction.h"
#include "Customer.h"
#include "CustomerCart.h"
using namespace std;

string Transaction::statusToString(CustomerStatus status) {
    switch (status) {
    case CustomerStatus::waiting:
        return "Waiting";
    case CustomerStatus::in_service:
        return "In Service";
    case CustomerStatus::done:
        return "Done";
    case CustomerStatus::unserved:
        return "Unserved";
    default:
        return "Unknown";
    }
}

Transaction::Transaction(int transactionNo, Customer* c)
    : TransactionNo(transactionNo),
    id(c->get_id()),
    type(c->get_type()),
    check_in_time(c->get_check_in_time()),
    num_items(c->get_num_items()),
    status(statusToString(c->get_status())),
    start_time(c->get_check_in_time()),
    waiting_time(c->get_waiting_time()),
    service_time(c->get_service_time()),
    finish_time(c->get_finish_time()),
    accepted_items(c->get_accepted_items()),
    rejected_units(c->get_rejected_units()),
    bill_total(c->get_bill_total()),
    counter_index(c->get_counter_index()),
    undone(c->is_undone())
{
    next = nullptr;
    prev = nullptr;
}

int Transaction::getTransactionNo() const {
    return TransactionNo;
}

int Transaction::getCustomerID() const {
    return id;
}

int Transaction::getCounterID() const {
    return counter_index;
}

int Transaction::getFinishTime() const {
    return finish_time;
}

double Transaction::getBill() const {
    return bill_total;
}

string Transaction::getStatus() const {
    return status;
}

void Transaction::setStatus(string value) {
    status = value;
}

int Transaction::getCheckInTime() const {
    return check_in_time;
}

int Transaction::getWaitingTime() const {
    return waiting_time;
}

int Transaction::getServiceTime() const {
    return service_time;
}

int Transaction::getNumItems() const {
    return num_items;
}


//////////////////////////////////
// Transactions Doubly Linked List
//////////////////////////////////

TransactionList::TransactionList() : head(nullptr), tail(nullptr), count(0) {}

TransactionList::~TransactionList() {
    while (!isEmpty()) pop_back();
}

void TransactionList::push_back(int transactionNo, Customer* customer) {
    Transaction* t = new Transaction(transactionNo, customer);
    t->next = nullptr;
    t->prev = tail;
    if (tail != nullptr) tail->next = t;
    else head = t;              // list was empty
    tail = t;
    count++;
}

void TransactionList::pop_back() {
    if (tail == nullptr) return;
    Transaction* old = tail;
    tail = tail->prev;
    if (tail != nullptr) tail->next = nullptr;
    else head = nullptr;        // list is now empty
    delete old;
    count--;
}

bool TransactionList::isEmpty() const { return head == nullptr; }
int TransactionList::size() const { return count; }
Transaction* TransactionList::get_head() const { return head; }
Transaction* TransactionList::get_tail() const { return tail; }