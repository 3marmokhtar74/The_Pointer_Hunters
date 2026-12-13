#include <iostream>
#include <fstream>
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
void Sorting(string key, string order, SortReport& report, ProductList& prodList);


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
        int timer = 0;
		file >> EVENTS;
        char op = '/';
        int TS = 0;
        file >> op >> TS;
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
                    int customerID, checkInTime = TS, numItems;
                    char customerType;
                    file >> customerType >> customerID >> numItems;
                    if (customerType == 'R') {
                        CustomerCart* cart = new CustomerCart();
                        for (int j = 0; j < numItems; j++) {
                            int productID, quantity;
                            file >> productID >> quantity;
                            Product* product = products.Find(productID);
                            if (product != nullptr) {
                                cart->Push(product, quantity);
                            }
                        }
                        Customer* customer = new Customer(customerID, R, checkInTime, cart, numItems);
                        customers.push_front(customer);
                    }
                    else if (customerType == 'E') {
                        CustomerCart* cart = new CustomerCart();
                        for (int j = 0; j < numItems; j++) {
                            int productID, quantity;
                            file >> productID >> quantity;
                            Product* product = products.Find(productID);
                            if (product != nullptr) {
                                cart->Push(product, quantity);
                            }
                        }
                        Customer* customer = new Customer(customerID, E, checkInTime, cart, numItems);
                        customers.push_front(customer);
                    }
                    operations.enqueue("C " + to_string(checkInTime) + " " + to_string(customerID) + " " + customerType + " " + to_string(numItems));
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
                    string key, order;
                    file >> key >> order;
                    operations.enqueue("O " + to_string(TS) + " " + key + " " + order);
                    break;
                }
                case 'R': {
                    int productID, stock;
                    file >> productID >> stock;
                    Product* prod = products.Find(productID);
                    prod->set_stock(prod->get_stock() + stock);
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
                    return;
                }
                }
                EVENTS--;
                if (EVENTS > 0) { file >> op >> TS; }
                else { TS = 0; }
            }
            //4. Automatically escalate the waiting Regular customers whose waiting time exceeds AutoE.
            // 
            //5. Assign the available counters to customers(starting with the Express customers), deducting the stock of each assigned customer.
            //

        }
        file.close();
        while (!customers.isEmpty()) {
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

void Sorting(string key, string order, SortReport& report, ProductList& prodList) {
    int size = prodList.Size();
    SortedProducts* ToSort = new SortedProducts(size);

}