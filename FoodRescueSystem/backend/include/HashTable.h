
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Donation.h"
#include <iostream>

using namespace std;

class DonationHashTable {
private:

    static const int TABLE_SIZE = 101;

    struct HashNode {
        int key;
        Donation* donation;
        HashNode* next;

        HashNode(int id, Donation* data) {
            key = id;
            donation = data;
            next = nullptr;
        }
    };

    HashNode* table[TABLE_SIZE];

    int hashFunction(int key) {
        return key % TABLE_SIZE;
    }

public:

    // CONSTRUCTOR

    DonationHashTable() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            table[i] = nullptr;
        }
    }

    // DESTRUCTOR

    ~DonationHashTable() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            HashNode* current = table[i];

            while (current != nullptr) {
                HashNode* temp = current;
                current = current->next;
                delete temp;
            }

            table[i] = nullptr;
        }
    }

    // PREVENT COPYING

    DonationHashTable(const DonationHashTable&) = delete;
    DonationHashTable& operator=(const DonationHashTable&) = delete;

    // INSERT DONATION

    bool insert(int key, Donation* donation) {
        if (key <= 0 || donation == nullptr) {
            return false;
        }

        int index = hashFunction(key);

        HashNode* current = table[index];

        while (current != nullptr) {
            if (current->key == key) {
                current->donation = donation;
                return true;
            }

            current = current->next;
        }

        HashNode* newNode = new HashNode(key, donation);

        newNode->next = table[index];
        table[index] = newNode;

        return true;
    }

    // SEARCH DONATION

    Donation* search(int key) {
        if (key <= 0) {
            return nullptr;
        }

        int index = hashFunction(key);

        HashNode* current = table[index];

        while (current != nullptr) {
            if (current->key == key) {
                return current->donation;
            }

            current = current->next;
        }

        return nullptr;
    }

    // REMOVE DONATION

    bool remove(int key) {
        if (key <= 0) {
            return false;
        }

        int index = hashFunction(key);

        HashNode* current = table[index];
        HashNode* previous = nullptr;

        while (current != nullptr) {
            if (current->key == key) {
                if (previous == nullptr) {
                    table[index] = current->next;
                }
                else {
                    previous->next = current->next;
                }

                delete current;
                return true;
            }

            previous = current;
            current = current->next;
        }

        return false;
    }

    // DISPLAY HASH TABLE

    void display() {
        cout << "\nDONATION HASH TABLE" << endl;
        cout << "===================" << endl;

        for (int i = 0; i < TABLE_SIZE; i++) {
            if (table[i] != nullptr) {
                cout << "Index " << i << ": ";

                HashNode* current = table[i];

                while (current != nullptr) {
                    cout << current->key << " -> ";
                    current = current->next;
                }

                cout << "NULL" << endl;
            }
        }
    }
};

#endif
