#include "Customer.h"
#include "CustomerCart.h"
Customer::Customer(int i, CustomerType t, int ct, CustomerCart* c, int items)
{
    id = i;
    type = t;
    check_in_time = ct;
    cart = c;
    num_items = items;
    status = waiting;
    start_time = -1;
    waiting_time = 0;
    service_time = 0;
    finish_time = -1;
    accepted_items = 0;
    rejected_units = 0;
    bill_total = 0;
    counter_index = -1;
    undone = false;
    prev = nullptr;
    next = nullptr;
}
Customer::~Customer()
{
    delete cart;
}
int Customer::get_id() const {
    return id;
}
CustomerType Customer::get_type() const {
    return type;
}
int Customer::get_check_in_time() const {
    return check_in_time;
}
CustomerCart* Customer::get_cart() const {
    return cart;
}
int Customer::get_num_items() const {
    return num_items;
}
CustomerStatus Customer::get_status() const {
    return status;
}
int Customer::get_start_time() const {
    return start_time;
}
int Customer::get_waiting_time() const {
    return waiting_time;
}
int Customer::get_service_time() const {
    return service_time;
}
int Customer::get_finish_time() const {
    return finish_time;
}
int Customer::get_accepted_items() const {
    return accepted_items;
}
int Customer::get_rejected_units() const {
    return rejected_units;
}
int Customer::get_bill_total() const {
    return bill_total;
}
int Customer::get_counter_index() const {
    return counter_index;
}
bool Customer::is_undone() {
    return undone;
}
void Customer::start_service(int now, int counter_no, int accepted, int rejected, int bill, int st)
{
    status = in_service;
    start_time = now;
    waiting_time = now - check_in_time;
    counter_index = counter_no;
    accepted_items = accepted;
    rejected_units = rejected;
    bill_total = bill;
    service_time = st;
    finish_time = check_in_time + waiting_time + service_time;
}
void Customer::set_bill_total(int total) {
    bill_total = total;
}
void Customer::set_accepted_items(int accepted) {
    accepted_items = accepted;
}
void Customer::set_rejected_units(int rejected) {
    rejected_units = rejected;
}
void Customer::set_counter_index(int index) {
    counter_index = index;
}
void Customer::mark_done() {
    status = done;
}
void Customer::mark_left() {
    status = left_store;
}
void Customer::mark_unserved(int rejected)
{
    status = unserved;
    rejected_units = rejected;
}
int Customer::get_priority_score() const
{
    return check_in_time + 2 * num_items;
}

void Customer::mark_undone() {
    undone = true;
}

Customers::Customers() {
    head = nullptr;
    tail = nullptr;
}

// ---- THE MISSING FUNCTION (fixes LNK2019 get_head) ----
Customer* Customers::get_head() {
    return head;
}

bool Customers::isEmpty() const {
    return head == nullptr;
}

void Customers::push_front(Customer* item) {
    Customer* n = item;
    if (head == nullptr) {
        head = n;
        tail = n;
    }
    else {
        n->next = head;
        head->prev = n;
        head = n;
    }
}

void Customers::push_back(Customer* item) {
    Customer* n = item;
    if (tail == nullptr) {
        head = n;
        tail = n;
    }
    else {
        tail->next = n;
        n->prev = tail;
        tail = n;
    }
}

bool Customers::pop_front() {
    if (head == nullptr)
        return false;

    Customer* temp = head;
    head = head->next;

    if (head == nullptr)
        tail = nullptr;
    else
        head->prev = nullptr;

    delete temp;
    return true;
}

bool Customers::pop_back() {
    if (tail == nullptr)
        return false;

    Customer* temp = tail;
    tail = tail->prev;

    if (tail == nullptr)
        head = nullptr;
    else
        tail->next = nullptr;

    delete temp;
    return true;
}

bool Customers::remove(int id) {
    Customer* cur = head;

    while (cur != nullptr) {
        if (cur->get_id() == id) {
            if (cur->prev != nullptr)
                cur->prev->next = cur->next;
            else
                head = cur->next;

            if (cur->next != nullptr)
                cur->next->prev = cur->prev;
            else
                tail = cur->prev;

            delete cur;
            return true;
        }

        cur = cur->next;
    }

    return false;
}

Customer* Customers::find(int id) const {
    Customer* cur = head;

    while (cur != nullptr) {
        if (cur->get_id() == id)
            return cur;

        cur = cur->next;
    }

    return nullptr;
}

Customers::~Customers() {
    while (head != nullptr) {
        Customer* temp = head;
        head = head->next;
        delete temp;
    }

    tail = nullptr;
}