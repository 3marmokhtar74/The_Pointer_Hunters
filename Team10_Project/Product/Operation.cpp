#include "Operation.h"
#include <iostream>
using namespace std;

OperationQueue::OperationQueue() {
    front = nullptr;
    rear = nullptr;
}

OperationQueue::~OperationQueue() {
    while (!isEmpty()) {
        dequeue();
    }
}

bool OperationQueue::isEmpty() {
    return front == nullptr;
}

void OperationQueue::enqueue(string time, string line) {
    OpNode* newNode = new OpNode;
    newNode->operationTime = time;
    newNode->operationLine = line;
    newNode->next = nullptr;

    if (isEmpty()) {
        front = newNode;
        rear = newNode;
    }
    else {
        rear->next = newNode;
        rear = newNode;
    }
}

void OperationQueue::dequeue() {
    if (isEmpty()) return;

    OpNode* temp = front;
    front = front->next;

    if (front == nullptr) {
        rear = nullptr;
    }

    delete temp;
}

string OperationQueue::RearOpLine() const {
    return rear->operationLine;
}

string OperationQueue::FrontOpLine() const {
    return front->operationLine;
}

string OperationQueue::RearOpTime() const {
    return rear->operationTime;
}

string OperationQueue::FrontOpTime() const {
    return front->operationTime;
}
