
#ifndef DONATION_H
#define DONATION_H

#include <iostream>
#include <string>

using namespace std;

struct Donation {
    int id;
    string foodName;
    string category;
    double quantity;
    double remainingQuantity;
    string expiryDate;
    string provider;
    string location;
    string status;

    Donation* next;

    Donation() {
        id = 0;
        quantity = 0;
        remainingQuantity = 0;
        status = "Available";
        next = nullptr;
    }
};

class DonationList {
private:
    Donation* head;
    int totalDonations;

public:
    DonationList() {
        head = nullptr;
        totalDonations = 0;
    }

    ~DonationList() {
        Donation* current = head;

        while (current != nullptr) {
            Donation* temp = current;
            current = current->next;
            delete temp;
        }
    }

    void addDonation(Donation donation) {
        Donation* newNode = new Donation(donation);
        newNode->next = nullptr;

        if (head == nullptr) {
            head = newNode;
        } else {
            Donation* current = head;

            while (current->next != nullptr) {
                current = current->next;
            }

            current->next = newNode;
        }

        totalDonations++;
    }

    Donation* searchDonation(int id) {
        Donation* current = head;

        while (current != nullptr) {
            if (current->id == id) {
                return current;
            }

            current = current->next;
        }

        return nullptr;
    }

    Donation* getHead() {
        return head;
    }

    int getTotalDonations() {
        return totalDonations;
    }

    bool isEmpty() {
        return head == nullptr;
    }
};

#endif
