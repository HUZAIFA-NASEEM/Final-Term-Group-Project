
#include <iostream>
#include "TransactionHistory.h"

using namespace std;

int main() {
    TransactionHistory history;

    history.addTransaction(
        1, 2001, 1001,
        "Test Organization",
        "Bread",
        2,
        "2026-12-21"
    );

    history.addTransaction(
        2, 2002, 1002,
        "Food Charity",
        "Rice",
        5,
        "2026-12-21"
    );

    cout << "FOOD RESCUE TRANSACTION HISTORY TEST\n";
    cout << "====================================\n";

    history.displayTransactions();

    cout << "\n\nTotal Transactions: "
         << history.getTotalTransactions() << endl;

    return 0;
}
