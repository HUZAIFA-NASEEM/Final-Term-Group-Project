
#ifndef TRANSACTION_HISTORY_H
#define TRANSACTION_HISTORY_H

#include <iostream>
#include <string>

using namespace std;

struct Transaction {
    int transactionId;
    int requestId;
    int donationId;
    string organization;
    string foodName;
    double allocatedQuantity;
    string transactionDate;
    Transaction* next;

    Transaction() {
        transactionId = 0;
        requestId = 0;
        donationId = 0;
        allocatedQuantity = 0;
        next = nullptr;
    }
};

class TransactionHistory {
private:
    Transaction* head;
    Transaction* tail;
    int totalTransactions;

public:
    TransactionHistory() {
        head = nullptr;
        tail = nullptr;
        totalTransactions = 0;
    }

    ~TransactionHistory() {
        Transaction* current = head;

        while (current != nullptr) {
            Transaction* temp = current;
            current = current->next;
            delete temp;
        }
    }

    void addTransaction(
        int transactionId,
        int requestId,
        int donationId,
        string organization,
        string foodName,
        double allocatedQuantity,
        string transactionDate
    ) {
        Transaction* newTransaction = new Transaction();

        newTransaction->transactionId = transactionId;
        newTransaction->requestId = requestId;
        newTransaction->donationId = donationId;
        newTransaction->organization = organization;
        newTransaction->foodName = foodName;
        newTransaction->allocatedQuantity = allocatedQuantity;
        newTransaction->transactionDate = transactionDate;

        if (head == nullptr) {
            head = newTransaction;
            tail = newTransaction;
        }
        else {
            tail->next = newTransaction;
            tail = newTransaction;
        }

        totalTransactions++;
    }

    void removeLastTransaction() {
        if (head == nullptr) {
            return;
        }

        if (head == tail) {
            delete head;
            head = nullptr;
            tail = nullptr;
        }
        else {
            Transaction* current = head;

            while (current->next != tail) {
                current = current->next;
            }

            delete tail;
            tail = current;
            tail->next = nullptr;
        }

        totalTransactions--;
    }

    Transaction* getHead() const {
        return head;
    }

    int getTotalTransactions() const {
        return totalTransactions;
    }

    bool isEmpty() const {
        return head == nullptr;
    }

    void displayTransactions() const {
        Transaction* current = head;

        while (current != nullptr) {
            cout << "\nTransaction ID: "
                 << current->transactionId;

            cout << "\nRequest ID: "
                 << current->requestId;

            cout << "\nDonation ID: "
                 << current->donationId;

            cout << "\nOrganization: "
                 << current->organization;

            cout << "\nFood: "
                 << current->foodName;

            cout << "\nAllocated Quantity: "
                 << current->allocatedQuantity;

            cout << "\nDate: "
                 << current->transactionDate;

            cout << "\n-----------------------------";

            current = current->next;
        }
    }
};

#endif
 