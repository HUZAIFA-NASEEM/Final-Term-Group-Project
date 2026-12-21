
#include <iostream>
#include "RequestQueue.h"
using namespace std;

int main() {
    RequestQueue requests;

    cout << "FOOD RESCUE QUEUE TEST\n";
    cout << "=====================\n";

    requests.enqueue(2001, 1001, "Edhi Foundation", 10);
    requests.enqueue(2002, 1001, "Saylani Welfare", 5);
    requests.enqueue(2003, 1001, "Local Shelter", 3);

    cout << "\nAll Food Requests:\n";
    requests.displayQueue();

    FoodRequest nextRequest;

    if (requests.dequeue(nextRequest)) {
        cout << "\nProcessing Oldest Request:\n";
        cout << "Request ID: " << nextRequest.requestId;
        cout << "\nOrganization: " << nextRequest.organization;
        cout << "\nQuantity: " << nextRequest.requestedQuantity << "\n";
    }

    cout << "\nRemaining Requests: "
         << requests.getTotalRequests() << "\n";

    return 0;
}
