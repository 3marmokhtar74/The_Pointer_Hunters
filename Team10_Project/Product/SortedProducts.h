#pragma once
#include <string>
using namespace std;

class Product;

class itemsToSort {
private:
	Product* product;
public:
	itemsToSort(Product* prod);
	Product* get_product() const;
};

class SortedProducts {
private:
	int size;
	string** prod;
	int timestamp;
	string order;
	string key;
public:
	SortedProducts* next;
	SortedProducts(itemsToSort** toSort, int size, int TS, char key, char order);
	~SortedProducts();
	string** get_sortedItems();
	int get_size() const;
	int get_timestamp() const;
	string get_order() const;
	string get_key() const;
};

class SortReport {
private:
	SortedProducts* front;
	SortedProducts* rear;
public:
	SortReport();
	~SortReport();
	void Enqueue(SortedProducts* item);
	void Dequeue();
	bool IsEmpty();
	SortedProducts* Front();
	SortedProducts* Rear();
};




