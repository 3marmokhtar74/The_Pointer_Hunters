#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>

#include "Product.h"
#include "Counter.h"
#include "Customer.h"
#include "CustomerCart.h"
#include "Operation.h"
#include "Transaction.h"
#include "SortedProducts.h"
using namespace std;

//Functions Headers
void Sorting(char key, char order, SortReport& report, ProductList& prodList, int time);
void QuickSort(itemsToSort** arr, int low, int high, char order);


int main() {
    ifstream file("input3.txt");
    string line;
    OperationQueue operations;
    ProductList products;
	Customers customers;
	TransactionStack transactions;
    SortReport sortReport;
    if (file.is_open())
    {
        int NoOfCounters, PAY, BAG, PE, PS, AutoE, regConunters = 0, expCounters = 0, NoOfProducts, EVENTS;
		file >> NoOfCounters >> PAY >> BAG >> PE >> PS;
        RegularCounter** regularCounters = new RegularCounter * [NoOfCounters];
        ExpressCounter** expressCounter = new ExpressCounter * [NoOfCounters];
        for (int i = 0; i < NoOfCounters; i++) {
            regularCounters[i] = nullptr;
            expressCounter[i] = nullptr;
        }
        for(int i = 0; i < NoOfCounters; i++) {
            string counterType;
            int openTime, breakTime, breakDuration;
            file >> counterType >> openTime >> breakTime >> breakDuration;
            if (counterType == "S") {
                regularCounters[regConunters] = new RegularCounter(openTime, breakTime, breakDuration);
                regConunters++;
            }
            else if (counterType == "E") {
                expressCounter[expCounters] = new ExpressCounter(openTime, breakTime, breakDuration);
                expCounters++;
            }
		}
		file >> AutoE >> NoOfProducts;
        for(int i = 0; i < NoOfProducts; i++) {
            int id, price, stock;
            string name, category;
            file >> id >> name >> category >> price >> stock;
            products.Add(id, name, category, price, stock);
		}
        int timer = -1;
		file >> EVENTS;
        char op = '/';
		char type = '/';
        int TS = 0;
        file >> op;
		if (op == 'C') {
			file >> type;
		}
		file >> TS;
        while (EVENTS > 0) {
            timer++;
            //1. Finish the services whose Finish Time = t: create their transactions and free their counters. Start the break of a counter that has reached its Break After.
            // 
            //2. End the breaks whose end time = t, and open the counters whose Open Time = t.
            // 
            //3. Execute all events whose timestamp = t, in the order they appear in the input file.
            while (TS == timer) {
                switch (op) {
                case 'A': {
                    int id, price, stock;
                    string name, category;
                    file >> id >> name >> category >> price >> stock;
                    products.Add(id, name, category, price, stock);
                    operations.enqueue("A " + to_string(TS) + " " + to_string(id) + " " + name + " " + category + " " + to_string(price) + " " + to_string(stock));
                    break;
                }
                case 'C': {
                    int customerID, numItems;
                    file >> customerID >> numItems;
                    if (type == 'R') {
                        CustomerCart* cart = new CustomerCart();
                        for (int j = 0; j < numItems; j++) {
                            int productID, quantity;
                            file >> productID >> quantity;
                            Product* product = products.Find(productID);
                            if (product != nullptr) {
                                cart->Push(product, quantity);
                            }
                        }
                        Customer* customer = new Customer(customerID, R, TS, cart, numItems);
                        customers.push_front(customer);
                    }
                    else if (type == 'E') {
                        CustomerCart* cart = new CustomerCart();
                        for (int j = 0; j < numItems; j++) {
                            int productID, quantity;
                            file >> productID >> quantity;
                            Product* product = products.Find(productID);
                            if (product != nullptr) {
                                cart->Push(product, quantity);
                            }
                        }
                        Customer* customer = new Customer(customerID, E, TS, cart, numItems);
                        customers.push_front(customer);
                    }
                    operations.enqueue("C " + to_string(TS) + " " + to_string(customerID) + " " + type + " " + to_string(numItems));
                    break;
                }
                case 'D': {
                    int productID;
                    file >> productID;
                    products.Remove(productID);
                    operations.enqueue("D " + to_string(TS) + " " + to_string(productID));
                    break;
                }
                case 'F': {
                    int productID;
                    file >> productID;
                    Product* foundProd= products.Find(productID);
                    operations.enqueue("F " + to_string(TS) + " " + to_string(productID));
                    break;
                }
                case 'G': {
                    string productName;
                    file >> productName;
                    Product* gotProd = products.Get(productName);
                    operations.enqueue("G " + to_string(TS) + " " + productName);
                    break;
                }
                case 'L': {
                    int customerID;
                    file >> customerID;
                    customers.remove(customerID);
                    operations.enqueue("L " + to_string(TS) + " " + to_string(customerID));
                    break;
                }
                case 'M': {
                    int productID, price, stock;
                    file >> productID >> price >> stock;
                    Product* prod = products.Find(productID);
                    if (prod != nullptr) {
                        prod->set_price(price);
                        prod->set_stock(stock);
                    }
                    operations.enqueue("M " + to_string(TS) + " " + to_string(productID) + " " + to_string(price) + " " + to_string(stock));
                    break;
                }
                case 'O': {
                    char key, order;
                    file >> key >> order;
                    if (key != 'P' && key != 'S') { break; }
                    Sorting(key, order, sortReport, products, TS);
                    operations.enqueue("O " + to_string(TS) + " " + key + " " + order);
                    break;
                }
                case 'R': {
                    int productID, stock;
                    file >> productID >> stock;
                    Product* prod = products.Find(productID);
                    if (prod) {
                        prod->set_stock(prod->get_stock() + stock);
                    }
                    operations.enqueue("R " + to_string(TS) + " " + to_string(productID) + " " + to_string(stock));
                    break;
                }
                case 'U': {
                    int customerID;
                    file >> customerID;
                    operations.enqueue("U " + to_string(TS) + " " + to_string(customerID));
                    break;
                }
                case 'Z': {
                    transactions.pop();
                    operations.enqueue("Z " + to_string(TS));
                    break;
                }
                default: {
                    cout << "An unindentified operation has been logged with no prior clear instruction for it" << endl;
                    return 0;
                }
                }
                EVENTS--;
                if (EVENTS > 0) { 
                    file >> op;
                    if (op == 'C') {
                        file >> type;
                    }
					file >> TS;
                }
                else { TS = 0; }
            }
            //4. Automatically escalate the waiting Regular customers whose waiting time exceeds AutoE.
            // 
            //5. Assign the available counters to customers(starting with the Express customers), deducting the stock of each assigned customer.
            //

        }
        file.close();
        /*while (!customers.isEmpty()) {
            timer++;
            //Note: You may copy your previous work up to here, since it is the same but just until all customers finish their purchases.
            // 
            // 
            //1. Finish the services whose Finish Time = t: create their transactions and free their counters. Start the break of a counter that has reached its Break After.
            // 
            //2. End the breaks whose end time = t, and open the counters whose Open Time = t.
            // 
            //4. Automatically escalate the waiting Regular customers whose waiting time exceeds AutoE.
            // 
            //5. Assign the available counters to customers(starting with the Express customers), deducting the stock of each assigned customer.
            //
        }*/

		ofstream outputFile("output.txt");
        if (outputFile.is_open()) {
			// Note: <iomanip> is included to use setw() for formatting output, setw() sets the width of the next output field, and left aligns the output within that field.
            outputFile << left
                << setw(5) << "FT"
                << setw(5) << "ID"
                << setw(5) << "CT"
                << setw(5) << "WT"
                << setw(5) << "ST"
                << setw(8) << "ITEMS"
                << setw(8) << "TOTAL"
                << setw(10) << "STATUS" << '\n';

            outputFile << string(51, '-') << '\n';

			outputFile << left << setw(5) << "Data" << '\n';

            outputFile << "\n--- Operations Log ---\n";
            
			while (!sortReport.IsEmpty()) {
				SortedProducts* sortedProducts = sortReport.Front();
				int time = sortedProducts->get_timestamp();
				string order = sortedProducts->get_order();
				string key = sortedProducts->get_key();
				string** sortedItems = sortedProducts->get_sortedItems();
				int size = sortedProducts->get_size();
				outputFile << "\n--- Sort Report (t=" << time << "): " << key << ", " << order << " ---\n";
				for (int i = 0; i < size; i++) {
					outputFile << left
						<< setw(8) << sortedItems[i][0]
						<< setw(15) << sortedItems[i][1]
						<< setw(10) << sortedItems[i][2]
						<< setw(10) << sortedItems[i][3] << '\n';
				}
                sortReport.Dequeue();
			}

            // Statistics
            /*outputFile << "\n--- Statistics ---\n";
            outputFile << "Customers: " << customers << '\n';
            outputFile << "Served: " << served << ", Unserved: " << unserved
                << ", Left: " << leftCustomers << '\n';
            outputFile << "Counters: " << counters << '\n';
            outputFile << "Avg Wait = " << avgWait << ", Avg Service = " << avgService << '\n';
            outputFile << "Transactions: " << transactions << ", Undone: " << undone
                << ", Revenue: " << revenue << '\n';
            outputFile << "Rejected units: " << rejectedUnits << '\n';*/

			outputFile.close();
        }
    }
    else {
		cout << "Unable to open file" << endl;
    }

    while (!operations.isEmpty())
    {
        string op = operations.Front();
		cout << op << endl;
		operations.dequeue();
    }
}

void Sorting(char key, char order, SortReport& report, ProductList& prodList, int time) {
    int size = prodList.Size();
    itemsToSort** ToSort = new itemsToSort*[size];
    prodList.ArrayTransform(ToSort, size);
    if (key == 'P') {
		// Quick Sort
		QuickSort(ToSort, 0, size - 1, order);
    }
    else{
		//Insertion Sort
        if (order == 'A') {
            for (int i = 1; i < size; i++) {
                itemsToSort* val = ToSort[i];
                int idx = i;
                for (int j = i - 1; j >= 0; j--) {
                    if (val->get_product()->get_stock() >= ToSort[j]->get_product()->get_stock()) {
                        break;
                    }
                    ToSort[j + 1] = ToSort[j];
                    idx--;
                }
                ToSort[idx] = val;
            }
        }
        else {
            for (int i = 1; i < size; i++) {
                itemsToSort* val = ToSort[i];
                int idx = i;
                for (int j = i - 1; j >= 0; j--) {
                    if (val->get_product()->get_stock() <= ToSort[j]->get_product()->get_stock()) {
                        break;
                    }
                    ToSort[j + 1] = ToSort[j];
                    idx--;
                }
                ToSort[idx] = val;
            }
        }
    }

	for (int i = 0; i < size; i++) {
		cout << ToSort[i]->get_product()->get_ID() << " " << ToSort[i]->get_product()->get_name() << " " << ToSort[i]->get_product()->get_category() << " " << ToSort[i]->get_product()->get_price() << " " << ToSort[i]->get_product()->get_stock() << endl;
	}
	SortedProducts* sortedProducts = new SortedProducts(ToSort, size, time, key, order);

	report.Enqueue(sortedProducts);

}
void QuickSort(itemsToSort** arr, int low, int high, char order) {
    if (order == 'A') {
        if (low >= high) { return; }

        int pivot = arr[high]->get_product()->get_price();
        int i = - 1;

        for (int j = low; j < high; j++) {
			if (i == -1 && arr[j]->get_product()->get_price() >= pivot) {
				i = j;
			}
			else if (i != -1 && arr[j]->get_product()->get_price() <= pivot) {
				itemsToSort* temp = arr[i];
				arr[i] = arr[j];
				arr[j] = temp;
				i++;
			}
        }
        if (i == -1) { i = high; }
        itemsToSort* temp = arr[i];
        arr[i] = arr[high];
        arr[high] = temp;

        QuickSort(arr, low, i - 1, order);
        QuickSort(arr, i + 1, high, order);
    }
    else {
		if (low >= high) { return; }
		int pivot = arr[high]->get_product()->get_price();
		int i = -1;
		for (int j = low; j < high; j++) {
			if (i == -1 && arr[j]->get_product()->get_price() <= pivot) {
				i = j;
			}
			else if (i != -1 && arr[j]->get_product()->get_price() >= pivot) {
				itemsToSort* temp = arr[i];
				arr[i] = arr[j];
				arr[j] = temp;
				i++;
			}
		}
		if (i == -1) { i = high; }
		itemsToSort* temp = arr[i];
		arr[i] = arr[high];
		arr[high] = temp;
		QuickSort(arr, low, i - 1, order);
		QuickSort(arr, i + 1, high, order);

    }
    
}