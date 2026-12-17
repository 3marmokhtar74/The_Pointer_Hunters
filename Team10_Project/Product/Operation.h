#pragma once
#include <string>
using namespace std;

struct OpNode {
    string operationTime = "";
    string operationLine = ""; 
    OpNode* next = nullptr;
};

class OperationQueue {
private:
    OpNode* front;
    OpNode* rear;

public:
    OperationQueue();
    ~OperationQueue();

    bool isEmpty();
    void enqueue(string time, string line);
    void dequeue();
    string RearOpLine() const;
    string FrontOpLine() const;
	string RearOpTime() const;
	string FrontOpTime() const;
};
