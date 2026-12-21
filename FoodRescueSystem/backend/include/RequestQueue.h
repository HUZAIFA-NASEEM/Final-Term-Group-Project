
#ifndef REQUESTQUEUE_H
#define REQUESTQUEUE_H

#include <iostream>
#include <string>

using namespace std;

// FOOD REQUEST NODE

struct FoodRequest {
    int requestId;
    int donationId;
    string organization;
    double requestedQuantity;
    string status;
    FoodRequest* next;

    FoodRequest()
        : requestId(0),
          donationId(0),
          requestedQuantity(0),
          status("Pending"),
          next(nullptr) {
    }

    FoodRequest(int reqId, int donId,
                string org, double quantity)
        : requestId(reqId),
          donationId(donId),
          organization(org),
          requestedQuantity(quantity),
          status("Pending"),
          next(nullptr) {
    }
};

// CUSTOM FIFO REQUEST QUEUE

class RequestQueue {
private:
    FoodRequest* front;
    FoodRequest* rear;
    int totalRequests;

public:

    // CONSTRUCTOR

    RequestQueue() {
        front = nullptr;
        rear = nullptr;
        totalRequests = 0;
    }

    // DESTRUCTOR

    ~RequestQueue() {
        FoodRequest* current = front;

        while (current != nullptr) {
            FoodRequest* temp = current;
            current = current->next;
            delete temp;
        }

        front = nullptr;
        rear = nullptr;
        totalRequests = 0;
    }

    // PREVENT ACCIDENTAL COPYING OF QUEUE POINTERS

    RequestQueue(const RequestQueue&) = delete;
    RequestQueue& operator=(const RequestQueue&) = delete;

    // ENQUEUE: ADD REQUEST AT REAR

    void enqueue(int requestId,
                 int donationId,
                 string organization,
                 double quantity) {

        FoodRequest* newRequest = new FoodRequest(
            requestId,
            donationId,
            organization,
            quantity
        );

        if (front == nullptr) {
            front = newRequest;
            rear = newRequest;
        }
        else {
            rear->next = newRequest;
            rear = newRequest;
        }

        totalRequests++;

        cout << "Request " << requestId
             << " added to queue." << endl;
    }

    // PEEK: VIEW OLDEST REQUEST WITHOUT REMOVING IT

    bool peek(FoodRequest& request) {
        if (front == nullptr) {
            return false;
        }

        request = *front;
        request.next = nullptr;

        return true;
    }

    // DEQUEUE: REMOVE OLDEST REQUEST

    bool dequeue(FoodRequest& request) {
        if (front == nullptr) {
            return false;
        }

        FoodRequest* temp = front;

        request = *temp;
        request.next = nullptr;

        front = front->next;

        if (front == nullptr) {
            rear = nullptr;
        }

        delete temp;
        totalRequests--;

        return true;
    }

    // REMOVE THE MOST RECENTLY ADDED REQUEST (USED IF CSV SAVE FAILS)

    bool removeLast() {
        if (front == nullptr) return false;

        if (front == rear) {
            delete front;
            front = nullptr;
            rear = nullptr;
            totalRequests = 0;
            return true;
        }

        FoodRequest* current = front;
        while (current->next != rear) current = current->next;
        delete rear;
        rear = current;
        rear->next = nullptr;
        totalRequests--;
        return true;
    }

    // GET FRONT NODE FOR JSON API

    FoodRequest* getFront() {
        return front;
    }

    // DISPLAY ALL PENDING REQUESTS

    void displayQueue() {
        if (front == nullptr) {
            cout << "No pending food requests." << endl;
            return;
        }

        FoodRequest* current = front;

        cout << "\nFOOD REQUEST QUEUE" << endl;
        cout << "==================" << endl;

        while (current != nullptr) {
            cout << "Request ID: "
                 << current->requestId << endl;

            cout << "Donation ID: "
                 << current->donationId << endl;

            cout << "Organization: "
                 << current->organization << endl;

            cout << "Requested Quantity: "
                 << current->requestedQuantity << endl;

            cout << "Status: "
                 << current->status << endl;

            cout << "------------------" << endl;

            current = current->next;
        }
    }

    // GET TOTAL REQUESTS

    int getTotalRequests() {
        return totalRequests;
    }

    // CHECK WHETHER QUEUE IS EMPTY

    bool isEmpty() {
        return front == nullptr;
    }
};

#endif
 