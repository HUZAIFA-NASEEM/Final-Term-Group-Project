
#include <iostream>
#include "ExpiryHeap.h"

using namespace std;

int main() {
    ExpiryMinHeap expiryHeap;

    expiryHeap.insert(ExpiryNode(1001, "Rice", "2026-12-25", 50));
    expiryHeap.insert(ExpiryNode(1002, "Milk", "2026-12-22", 20));
    expiryHeap.insert(ExpiryNode(1003, "Bread", "2026-12-21", 30));

    cout << "FOOD RESCUE EXPIRY MIN-HEAP TEST" << endl;
    cout << "================================" << endl;

    cout << "Total Donations: " << expiryHeap.getSize() << endl;
    cout << "\nExpiry Priority Order:\n" << endl;

    expiryHeap.displayPriorityOrder();

    return 0;
}
