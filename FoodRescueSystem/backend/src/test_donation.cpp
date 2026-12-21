
#include <iostream>
#include "Donation.h"

using namespace std;

int main() {
    DonationList donations;

    Donation d1;
    d1.id = 1001;
    d1.foodName = "Rice";
    d1.category = "Grains";
    d1.quantity = 50;
    d1.remainingQuantity = 50;
    d1.expiryDate = "2026-12-25";
    d1.provider = "City Restaurant";
    d1.location = "Islamabad";

    Donation d2;
    d2.id = 1002;
    d2.foodName = "Bread";
    d2.category = "Bakery";
    d2.quantity = 30;
    d2.remainingQuantity = 30;
    d2.expiryDate = "2026-12-22";
    d2.provider = "Fresh Bakery";
    d2.location = "Rawalpindi";

    donations.addDonation(d1);
    donations.addDonation(d2);

    cout << "FOOD RESCUE LINKED LIST TEST\n";
    cout << "============================\n";

    cout << "Total Donations: "
         << donations.getTotalDonations() << "\n\n";

    Donation* current = donations.getHead();

    while (current != nullptr) {
        cout << "Donation ID: " << current->id << endl;
        cout << "Food: " << current->foodName << endl;
        cout << "Quantity: " << current->quantity << " kg" << endl;
        cout << "Provider: " << current->provider << endl;
        cout << "----------------------------\n";

        current = current->next;
    }

    Donation* result = donations.searchDonation(1002);

    if (result != nullptr) {
        cout << "\nSearch Successful: "
             << result->foodName << endl;
    } else {
        cout << "\nDonation Not Found\n";
    }

    return 0;
}
