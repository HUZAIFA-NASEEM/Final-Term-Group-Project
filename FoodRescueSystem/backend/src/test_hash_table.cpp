
#include <iostream>
#include "Donation.h"
#include "HashTable.h"

using namespace std;

int main() {

    DonationHashTable hashTable;

    Donation donation1;
    donation1.id = 1001;
    donation1.foodName = "Rice";
    donation1.quantity = 50;

    Donation donation2;
    donation2.id = 1002;
    donation2.foodName = "Bread";
    donation2.quantity = 30;

    hashTable.insert(donation1.id, &donation1);
    hashTable.insert(donation2.id, &donation2);

    cout << "DONATION HASH TABLE TEST" << endl;
    cout << "=========================" << endl;

    Donation* result = hashTable.search(1001);

    if (result != nullptr) {
        cout << "Donation Found!" << endl;
        cout << "ID: " << result->id << endl;
        cout << "Food: " << result->foodName << endl;
        cout << "Quantity: " << result->quantity << endl;
    }
    else {
        cout << "Donation not found." << endl;
    }

    hashTable.display();

    cout << "\nTesting invalid ID..." << endl;

    if (hashTable.search(9999) == nullptr) {
        cout << "Invalid ID correctly not found." << endl;
    }

    return 0;
}
