
#include <iostream>
#include "Transaction.h"
#include "Customer.h"
#include "CustomerCart.h"

Transaction::Transaction(int transactionNo, Customer* c)
    : TransactionNo(transactionNo),
    id(c->get_id()),
    type(c->get_type()),
    check_in_time(c->get_check_in_time()),
    cart(new CustomerCart(*c->get_cart())),
    num_items(c->get_num_items()),
    status(c->get_status()),
    start_time(c->get_start_time()),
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
}

Transaction::~Transaction()
{
    delete cart;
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

CustomerCart* Transaction::getCart() const {
    return cart;
}

double Transaction::getBill() const {
    return bill_total;
}


// TransactionStack

TransactionStack::TransactionStack()
{
    top = nullptr;
    count = 0;
}

TransactionStack::~TransactionStack()
{
    while (!isEmpty()) {
        pop();
    }
}

void TransactionStack::push(int transactionNo, Customer* customer)
{
    Transaction* trn = new Transaction(transactionNo, customer);

    trn->next = top;
    top = trn;

    count++;
}

void TransactionStack::pop()
{
    if (isEmpty()) {
        return;
    }

    Transaction* trn = top;
    top = top->next;

    delete trn;
    count--;
}

bool TransactionStack::isEmpty() const
{
    return top == nullptr;
}

Transaction* TransactionStack::peek() const
{
    return top;
}
