#include <iostream>
#include <string>
#include "SortedProducts.h"
#include "Product.h"
using namespace std;

itemsToSort::itemsToSort(Product* prod)
{
    product = prod;
}

Product* itemsToSort::get_product() const {
    return product;
}

SortedProducts::SortedProducts(itemsToSort** toSort, int size, int TS, char key, char order)
{
    this->size = size;
    this->timestamp = TS;
	if (order == 'A') { this->order = "Ascending"; }
	else { this->order = "Descending"; }
    if(key == 'P') { this->key = "Price"; }
    else { this->key = "Stock"; }
    prod = new string* [size];
    for (int i = 0; i < size; i++) {
        prod[i] = new string[4];
        prod[i][0] = to_string(toSort[i]->get_product()->get_ID());
        prod[i][1] = toSort[i]->get_product()->get_name();
        prod[i][2] = to_string(toSort[i]->get_product()->get_price());
        prod[i][3] = to_string(toSort[i]->get_product()->get_stock());
    }
    next = nullptr;
}

SortedProducts::~SortedProducts()
{
    for (int i = 0; i < size; i++) {
        delete[] prod[i];
    }
    delete[] prod;
}

string** SortedProducts::get_sortedItems()
{
    return prod;
}

int SortedProducts::get_size() const {
	return size;
}

int SortedProducts::get_timestamp() const {
	return timestamp;
}

string SortedProducts::get_order() const {
	return order;
}

string SortedProducts::get_key() const {
	return key;
}

SortReport::SortReport()
{
    front = nullptr;
    rear = nullptr;
}

SortReport::~SortReport()
{
    while (!IsEmpty()) { 
        Dequeue(); 
    }
}

bool SortReport::IsEmpty()
{
    return front == nullptr;
}

void SortReport::Enqueue(SortedProducts* item)
{
    if (item == nullptr) { return; }
    item->next = nullptr;
    if (IsEmpty())
    {
        front = item;
        rear = item;
    }
    else
    {
        rear->next = item;
        rear = item;
    }
}

void SortReport::Dequeue()
{
    if (IsEmpty()) { return; }
    SortedProducts* temp = front;
    front = front->next;
    if (front == nullptr) { rear = nullptr; }
    delete temp;
}

SortedProducts* SortReport::Front()
{
    return front;
}

SortedProducts* SortReport::Rear()
{
    return rear;
}

