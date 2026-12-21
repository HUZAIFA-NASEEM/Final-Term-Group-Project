# Food Rescue and Waste Management System

A C++20 DSA project with a browser-based dashboard. It connects food donors with recipient organizations, prioritizes food by expiry date, processes requests in FIFO order, records allocations, and demonstrates shortest-path routing.

## Technology
- C++20 backend using Winsock (Windows)
- HTML, CSS and JavaScript frontend
- CSV files for persistent records
- Custom Linked List, Min-Heap, FIFO Queue and Hash Table

## Project structure
```text
FoodRescueSystem/
  backend/
    src/           HTTP server and component tests
    data/          donations.csv, requests.csv, transactions.csv
  frontend/
    index.html
    css/style.css
    js/app.js
  CMakeLists.txt
  README.md
```

## Build and run (Windows PowerShell + MSYS2 UCRT64)
Run commands from the project root:

```powershell
g++ -std=c++20 -I backend/include backend/src/main.cpp -o "$env:TEMP\foodrescue_server.exe" -lws2_32
& "$env:TEMP\foodrescue_server.exe"
```

Keep the server terminal open, then open `http://localhost:8080` in your browser. The backend serves the frontend and API from the project root.

## DSA components
1. Donation Linked List: stores donation records.
2. Expiry Min-Heap: prioritizes available donations by earliest expiry date.
3. Request FIFO Queue: processes pending requests in arrival order.
4. Donation Hash Table: searches donations by ID using separate chaining.
5. Transaction History Linked List: stores completed allocations.
7. Sorting and searching: the donations API supports searching by ID, food, provider or category, and sorting by expiry, remaining quantity or food name.

## API endpoints
| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/status` | Backend status |
| GET | `/api/dashboard` | Live dashboard totals |
| GET | `/api/donations` | Donation records |
| GET | `/api/donations?search=Bread&sort=expiry` | Search and sort donations |
| POST | `/api/donations` | Register a donation |
| GET | `/api/priority` | Expiry Min-Heap order |
| GET | `/api/requests` | Pending FIFO requests |
| POST | `/api/requests` | Add a pending request |
| POST | `/api/requests/process` | Process the oldest request |
| GET | `/api/transactions` | Completed allocation history |
| GET | `/api/organizations` | Organizations in stored records |

## Persistent data
- `backend/data/donations.csv`: donation records and remaining quantities.
- `backend/data/requests.csv`: pending requests, restored in FIFO order at startup.
- `backend/data/transactions.csv`: completed allocations.


## Component tests
Compile and run each test from the project root:

```powershell
g++ -std=c++20 -I backend/include backend/src/test_donation.cpp -o "$env:TEMP\test_donation.exe"
& "$env:TEMP\test_donation.exe"

g++ -std=c++20 -I backend/include backend/src/test_expiry_heap.cpp -o "$env:TEMP\test_expiry_heap.exe"
& "$env:TEMP\test_expiry_heap.exe"

g++ -std=c++20 -I backend/include backend/src/test_request_queue.cpp -o "$env:TEMP\test_request_queue.exe"
& "$env:TEMP\test_request_queue.exe"

g++ -std=c++20 -I backend/include backend/src/test_hash_table.cpp -o "$env:TEMP\test_hash_table.exe"
& "$env:TEMP\test_hash_table.exe"

g++ -std=c++20 -I backend/include backend/src/test_transaction_history.cpp -o "$env:TEMP\test_transaction_history.exe"
& "$env:TEMP\test_transaction_history.exe"

```

## Important note
