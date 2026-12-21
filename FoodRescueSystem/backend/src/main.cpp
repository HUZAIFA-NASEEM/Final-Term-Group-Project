 
#include <algorithm>
#include <vector>
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <cstdlib>
#include <iomanip>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <ctime>

#include <winsock2.h>
#include <ws2tcpip.h>

#include "Donation.h"
#include "ExpiryHeap.h"
#include "RequestQueue.h"
#include "HashTable.h"
#include "TransactionHistory.h"

using namespace std;
namespace fs = std::filesystem;

const int PORT = 8080;

const string DATA_FILE = "backend/data/donations.csv";
const string TRANSACTION_FILE = "backend/data/transactions.csv";
const string REQUEST_FILE = "backend/data/requests.csv";

DonationList donationList;
DonationHashTable donationHashTable;
RequestQueue requestQueue;
TransactionHistory transactionHistory;

int nextDonationId = 1001;
int nextRequestId = 2001;
int nextTransactionId = 1;

// JSON HELPERS

string jsonEscape(const string& value) {
    string result;

    for (char c : value) {
        if (c == '"') result += "\\\"";
        else if (c == '\\') result += "\\\\";
        else if (c == '\n') result += "\\n";
        else if (c == '\r') result += "\\r";
        else if (c == '\t') result += "\\t";
        else result += c;
    }

    return result;
}

string getJsonString(const string& json, const string& key) {
    string search = "\"" + key + "\"";
    size_t pos = json.find(search);

    if (pos == string::npos) return "";

    pos = json.find(':', pos + search.length());

    if (pos == string::npos) return "";

    pos = json.find('"', pos + 1);

    if (pos == string::npos) return "";

    string result;
    bool escaped = false;

    for (size_t i = pos + 1; i < json.length(); i++) {
        char c = json[i];

        if (escaped) {
            if (c == 'n') result += '\n';
            else if (c == 'r') result += '\r';
            else if (c == 't') result += '\t';
            else result += c;

            escaped = false;
        }
        else if (c == '\\') {
            escaped = true;
        }
        else if (c == '"') {
            return result;
        }
        else {
            result += c;
        }
    }

    return "";
}

double getJsonNumber(const string& json, const string& key) {
    string search = "\"" + key + "\"";
    size_t pos = json.find(search);

    if (pos == string::npos) return -1;

    pos = json.find(':', pos + search.length());

    if (pos == string::npos) return -1;

    pos++;

    while (pos < json.length() &&
           isspace(static_cast<unsigned char>(json[pos]))) {
        pos++;
    }

    try {
        size_t used = 0;
        double value = stod(json.substr(pos), &used);

        return used > 0 ? value : -1;
    }
    catch (...) {
        return -1;
    }
}

// CSV HELPERS

string csvEscape(const string& value) {
    string result = "\"";

    for (char c : value) {
        if (c == '"') result += "\"\"";
        else result += c;
    }

    result += "\"";

    return result;
}

vector<string> parseCsvLine(const string& line) {
    vector<string> fields;
    string field;
    bool insideQuotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];

        if (c == '"') {
            if (insideQuotes &&
                i + 1 < line.size() &&
                line[i + 1] == '"') {

                field += '"';
                i++;
            }
            else {
                insideQuotes = !insideQuotes;
            }
        }
        else if (c == ',' && !insideQuotes) {
            fields.push_back(field);
            field.clear();
        }
        else {
            field += c;
        }
    }

    fields.push_back(field);
    for (string& value : fields) {
        if (!value.empty() && value.back() == '\r') value.pop_back();
    }

    return fields;
}

// CURRENT DATE

string getCurrentDate() {
    time_t now = time(nullptr);
    tm localTime{};

    localtime_s(&localTime, &now);

    stringstream date;
    date << put_time(&localTime, "%Y-%m-%d");

    return date.str();
}

// SAVE DONATIONS

bool saveDonations() {
    try {
        fs::create_directories("backend/data");

        cout << "\n[DEBUG] Saving donations to: "
             << fs::absolute(DATA_FILE).string() << endl;

        ofstream file(DATA_FILE, ios::out | ios::trunc);

        if (!file.is_open()) {
            cerr << "[SAVE ERROR] Could not open donations.csv."
                 << endl;
            return false;
        }

        file << "id,foodName,category,quantity,remainingQuantity,"
             << "expiryDate,provider,location,status\n";

        Donation* current = donationList.getHead();

        while (current != nullptr) {
            file << current->id << ","
                 << csvEscape(current->foodName) << ","
                 << csvEscape(current->category) << ","
                 << setprecision(15) << current->quantity << ","
                 << setprecision(15) << current->remainingQuantity << ","
                 << csvEscape(current->expiryDate) << ","
                 << csvEscape(current->provider) << ","
                 << csvEscape(current->location) << ","
                 << csvEscape(current->status) << "\n";

            current = current->next;
        }

        file.flush();

        if (!file.good()) {
            cerr << "[SAVE ERROR] Writing or flushing CSV failed."
                 << endl;
            file.close();
            return false;
        }

        file.close();

        if (file.fail()) {
            cerr << "[SAVE ERROR] Closing CSV file failed."
                 << endl;
            return false;
        }

        cout << "[SUCCESS] Donations saved successfully." << endl;
        return true;
    }
    catch (const exception& e) {
        cerr << "[SAVE EXCEPTION] " << e.what() << endl;
        return false;
    }
}

// LOAD DONATIONS

void loadDonations() {
    ifstream file(DATA_FILE);

    if (!file.is_open()) {
        cout << "No previous donation file found." << endl;
        return;
    }

    string line;
    getline(file, line);

    int loaded = 0;

    while (getline(file, line)) {
        vector<string> fields = parseCsvLine(line);

        if (fields.size() != 9) continue;

        try {
            Donation donation;

            donation.id = stoi(fields[0]);
            donation.foodName = fields[1];
            donation.category = fields[2];
            donation.quantity = stod(fields[3]);
            donation.remainingQuantity = stod(fields[4]);
            donation.expiryDate = fields[5];
            donation.provider = fields[6];
            donation.location = fields[7];
            donation.status = fields[8];

            if (donation.id <= 0 ||
                donation.quantity <= 0 ||
                donation.remainingQuantity < 0 ||
                donation.remainingQuantity > donation.quantity) {
                continue;
            }

            donationList.addDonation(donation);

            Donation* addedDonation =
                donationList.searchDonation(donation.id);

            if (addedDonation != nullptr) {
                donationHashTable.insert(
                    addedDonation->id,
                    addedDonation
                );
            }

            if (donation.id >= nextDonationId) {
                nextDonationId = donation.id + 1;
            }

            loaded++;
        }
        catch (...) {
            cout << "Skipping invalid donation record." << endl;
        }
    }

    cout << "Loaded " << loaded << " saved donations." << endl;
    cout << "Donation Hash Table populated." << endl;
}

// SAVE TRANSACTIONS

bool saveTransactions() {
    try {
        fs::create_directories("backend/data");

        ofstream file(
            TRANSACTION_FILE,
            ios::out | ios::trunc
        );

        if (!file.is_open()) {
            cerr << "[TRANSACTION ERROR] Cannot open transactions.csv."
                 << endl;
            return false;
        }

        file << "transactionId,requestId,donationId,"
             << "organization,foodName,allocatedQuantity,"
             << "transactionDate\n";

        Transaction* current = transactionHistory.getHead();

        while (current != nullptr) {
            file << current->transactionId << ","
                 << current->requestId << ","
                 << current->donationId << ","
                 << csvEscape(current->organization) << ","
                 << csvEscape(current->foodName) << ","
                 << setprecision(15)
                 << current->allocatedQuantity << ","
                 << csvEscape(current->transactionDate)
                 << "\n";

            current = current->next;
        }

        file.flush();

        if (!file.good()) {
            cerr << "[TRANSACTION ERROR] CSV writing failed."
                 << endl;
            file.close();
            return false;
        }

        file.close();

        if (file.fail()) {
            cerr << "[TRANSACTION ERROR] CSV closing failed."
                 << endl;
            return false;
        }

        cout << "[SUCCESS] Transaction history saved." << endl;
        return true;
    }
    catch (const exception& e) {
        cerr << "[TRANSACTION ERROR] "
             << e.what() << endl;
        return false;
    }
}

// LOAD TRANSACTIONS

void loadTransactions() {
    ifstream file(TRANSACTION_FILE);

    if (!file.is_open()) {
        cout << "No previous transaction history found." << endl;
        return;
    }

    string line;
    getline(file, line);

    int loaded = 0;

    while (getline(file, line)) {
        vector<string> fields = parseCsvLine(line);

        if (fields.size() != 7) continue;

        try {
            int transactionId = stoi(fields[0]);
            int requestId = stoi(fields[1]);
            int donationId = stoi(fields[2]);
            double quantity = stod(fields[5]);

            if (transactionId <= 0 ||
                requestId <= 0 ||
                donationId <= 0 ||
                quantity <= 0) {
                continue;
            }

            transactionHistory.addTransaction(
                transactionId,
                requestId,
                donationId,
                fields[3],
                fields[4],
                quantity,
                fields[6]
            );

            if (transactionId >= nextTransactionId) {
                nextTransactionId = transactionId + 1;
            }

            if (requestId >= nextRequestId) {
                nextRequestId = requestId + 1;
            }

            loaded++;
        }
        catch (...) {
            cout << "Skipping invalid transaction record." << endl;
        }
    }

    cout << "Loaded " << loaded
         << " previous transactions." << endl;
}

// SAVE PENDING REQUESTS. skipFront=true writes the queue without its oldest item.
bool saveRequests(bool skipFront = false) {
    try {
        fs::create_directories("backend/data");
        string temporaryFile = REQUEST_FILE + ".tmp";
        ofstream file(temporaryFile, ios::out | ios::trunc);
        if (!file.is_open()) return false;

        file << "requestId,donationId,organization,requestedQuantity,status\n";
        FoodRequest* current = requestQueue.getFront();
        bool skip = skipFront;
        while (current != nullptr) {
            if (skip) {
                skip = false;
                current = current->next;
                continue;
            }
            file << current->requestId << ","
                 << current->donationId << ","
                 << csvEscape(current->organization) << ","
                 << setprecision(15) << current->requestedQuantity << ","
                 << csvEscape(current->status) << "\n";
            current = current->next;
        }
        file.flush();
        if (!file.good()) { file.close(); fs::remove(temporaryFile); return false; }
        file.close();
        if (file.fail()) { fs::remove(temporaryFile); return false; }

        std::error_code error;
        fs::rename(temporaryFile, REQUEST_FILE, error);
        if (error) {
            fs::remove(REQUEST_FILE, error);
            error.clear();
            fs::rename(temporaryFile, REQUEST_FILE, error);
        }
        if (error) { fs::remove(temporaryFile); return false; }
        cout << "[SUCCESS] Pending requests saved." << endl;
        return true;
    }
    catch (const exception& e) {
        cerr << "[REQUEST SAVE ERROR] " << e.what() << endl;
        return false;
    }
}

void loadRequests() {
    ifstream file(REQUEST_FILE);
    if (!file.is_open()) {
        cout << "No previous pending request file found." << endl;
        return;
    }
    string line;
    getline(file, line);
    int loaded = 0;
    while (getline(file, line)) {
        vector<string> fields = parseCsvLine(line);
        if (fields.size() != 5) continue;
        try {
            int requestId = stoi(fields[0]);
            int donationId = stoi(fields[1]);
            double quantity = stod(fields[3]);
            Donation* donation = donationHashTable.search(donationId);
            if (requestId <= 0 || donationId <= 0 || quantity <= 0 ||
                fields[2].empty() || donation == nullptr) continue;
            requestQueue.enqueue(requestId, donationId, fields[2], quantity);
            if (requestId >= nextRequestId) nextRequestId = requestId + 1;
            loaded++;
        }
        catch (...) { cout << "Skipping invalid pending request record." << endl; }
    }
    cout << "Loaded " << loaded << " pending requests." << endl;
}

string queryValue(const string& query, const string& key) {
    string token = key + "=";
    size_t pos = query.find(token);
    if (pos == string::npos) return "";
    pos += token.size();
    size_t end = query.find('&', pos);
    string raw = query.substr(pos, end == string::npos ? string::npos : end - pos);
    string value;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '+') value += ' ';
        else if (raw[i] == '%' && i + 2 < raw.size()) {
            try { value += static_cast<char>(stoi(raw.substr(i + 1, 2), nullptr, 16)); i += 2; }
            catch (...) { value += raw[i]; }
        } else value += raw[i];
    }
    return value;
}

string dashboardJson() {
    int total = donationList.getTotalDonations();
    int pending = requestQueue.getTotalRequests();
    double available = 0, rescued = 0;
    Donation* d = donationList.getHead();
    while (d) {
        available += d->remainingQuantity;
        rescued += d->quantity - d->remainingQuantity;
        d = d->next;
    }
    return "{\"success\":true,\"totalDonations\":" + to_string(total) +
        ",\"availableFood\":" + to_string(available) +
        ",\"rescuedFood\":" + to_string(rescued) +
        ",\"pendingRequests\":" + to_string(pending) +
        ",\"totalTransactions\":" + to_string(transactionHistory.getTotalTransactions()) + "}";
}

string organizationsJson() {
    vector<string> organizations;
    Donation* d = donationList.getHead();
    while (d) {
        if (!d->provider.empty() && find(organizations.begin(), organizations.end(), d->provider) == organizations.end())
            organizations.push_back(d->provider);
        d = d->next;
    }
    Transaction* t = transactionHistory.getHead();
    while (t) {
        if (!t->organization.empty() && find(organizations.begin(), organizations.end(), t->organization) == organizations.end())
            organizations.push_back(t->organization);
        t = t->next;
    }
    string result = "{\"success\":true,\"organizations\":[";
    for (size_t i = 0; i < organizations.size(); ++i) {
        if (i) result += ",";
        result += "\"" + jsonEscape(organizations[i]) + "\"";
    }
    result += "],\"total\":" + to_string(organizations.size()) + "}";
    return result;
}


// FRONTEND FILE HELPERS

string readFile(const string& path) {
    ifstream file(path, ios::binary);

    if (!file) return "";

    stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

string getContentType(const string& path) {
    if (path.ends_with(".html")) return "text/html";
    if (path.ends_with(".css")) return "text/css";
    if (path.ends_with(".js")) return "application/javascript";

    return "text/plain";
}

// HTTP RESPONSE

void sendResponse(
    SOCKET client,
    int status,
    const string& contentType,
    const string& body
) {
    string statusText =
        status == 200 ? "OK" :
        status == 201 ? "Created" :
        status == 400 ? "Bad Request" :
        status == 404 ? "Not Found" :
        "Internal Server Error";

    string response =
        "HTTP/1.1 " + to_string(status) + " " + statusText + "\r\n" +
        "Content-Type: " + contentType + "; charset=utf-8\r\n" +
        "Content-Length: " + to_string(body.size()) + "\r\n" +
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Connection: close\r\n\r\n" + body;

    size_t sent = 0;

    while (sent < response.size()) {
        int result = send(
            client,
            response.c_str() + sent,
            static_cast<int>(response.size() - sent),
            0
        );

        if (result <= 0) break;

        sent += result;
    }
}

// DONATIONS JSON

string donationsJson(const string& search = "", const string& sortBy = "") {
    vector<Donation*> items;
    Donation* current = donationList.getHead();
    string needle = search;
    transform(needle.begin(), needle.end(), needle.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
    while (current) {
        string food = current->foodName;
        string provider = current->provider;
        string category = current->category;
        transform(food.begin(), food.end(), food.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
        transform(provider.begin(), provider.end(), provider.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
        transform(category.begin(), category.end(), category.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
        if (needle.empty() || food.find(needle) != string::npos || provider.find(needle) != string::npos || category.find(needle) != string::npos || to_string(current->id).find(needle) != string::npos)
            items.push_back(current);
        current = current->next;
    }
    if (sortBy == "expiry") {
        stable_sort(items.begin(), items.end(), [](Donation* a, Donation* b) { return a->expiryDate < b->expiryDate; });
    } else if (sortBy == "quantity") {
        stable_sort(items.begin(), items.end(), [](Donation* a, Donation* b) { return a->remainingQuantity > b->remainingQuantity; });
    } else if (sortBy == "name") {
        stable_sort(items.begin(), items.end(), [](Donation* a, Donation* b) { return a->foodName < b->foodName; });
    }
    string result = "{\"success\":true,\"donations\":[";
    for (size_t i = 0; i < items.size(); ++i) {
        Donation* d = items[i];
        if (i) result += ",";
        result += "{\"id\":" + to_string(d->id) +
            ",\"foodName\":\"" + jsonEscape(d->foodName) +
            "\",\"category\":\"" + jsonEscape(d->category) +
            "\",\"quantity\":" + to_string(d->quantity) +
            ",\"remainingQuantity\":" + to_string(d->remainingQuantity) +
            ",\"expiryDate\":\"" + jsonEscape(d->expiryDate) +
            "\",\"provider\":\"" + jsonEscape(d->provider) +
            "\",\"location\":\"" + jsonEscape(d->location) +
            "\",\"status\":\"" + jsonEscape(d->status) + "\"}";
    }
    result += "],\"total\":" + to_string(items.size()) + "}";
    return result;
}

// EXPIRY PRIORITY JSON

string priorityJson() {
    ExpiryMinHeap expiryHeap;

    Donation* current = donationList.getHead();

    while (current != nullptr) {
        if (current->remainingQuantity > 0 &&
            current->status != "Expired" &&
            current->status != "Fully Allocated") {

            expiryHeap.insert(
                ExpiryNode(
                    current->id,
                    current->foodName,
                    current->expiryDate,
                    current->remainingQuantity
                )
            );
        }

        current = current->next;
    }

    string result = "{\"success\":true,\"priority\":[";
    bool first = true;
    int total = 0;

    while (!expiryHeap.isEmpty()) {
        ExpiryNode node = expiryHeap.extractMin();

        if (!first) result += ",";

        first = false;
        total++;

        result += "{";
        result += "\"donationId\":" + to_string(node.donationId) + ",";
        result += "\"foodName\":\"" +
                  jsonEscape(node.foodName) + "\",";
        result += "\"expiryDate\":\"" +
                  jsonEscape(node.expiryDate) + "\",";
        result += "\"remainingQuantity\":" +
                  to_string(node.remainingQuantity);
        result += "}";
    }

    result += "],\"total\":" + to_string(total) + "}";

    return result;
}

// REQUEST QUEUE JSON

string requestsJson() {
    string result = "{\"success\":true,\"requests\":[";

    FoodRequest* current = requestQueue.getFront();
    bool first = true;

    while (current != nullptr) {
        if (!first) result += ",";

        first = false;

        result += "{";
        result += "\"requestId\":" + to_string(current->requestId) + ",";
        result += "\"donationId\":" + to_string(current->donationId) + ",";
        result += "\"organization\":\"" +
                  jsonEscape(current->organization) + "\",";
        result += "\"requestedQuantity\":" +
                  to_string(current->requestedQuantity) + ",";
        result += "\"status\":\"" +
                  jsonEscape(current->status) + "\"";
        result += "}";

        current = current->next;
    }

    result += "],\"total\":" +
              to_string(requestQueue.getTotalRequests()) + "}";

    return result;
}

// TRANSACTION HISTORY JSON

string transactionsJson() {
    string result =
        "{\"success\":true,\"transactions\":[";

    Transaction* current = transactionHistory.getHead();
    bool first = true;

    while (current != nullptr) {
        if (!first) result += ",";

        first = false;

        result += "{";
        result += "\"transactionId\":" +
                  to_string(current->transactionId) + ",";
        result += "\"requestId\":" +
                  to_string(current->requestId) + ",";
        result += "\"donationId\":" +
                  to_string(current->donationId) + ",";
        result += "\"organization\":\"" +
                  jsonEscape(current->organization) + "\",";
        result += "\"foodName\":\"" +
                  jsonEscape(current->foodName) + "\",";
        result += "\"allocatedQuantity\":" +
                  to_string(current->allocatedQuantity) + ",";
        result += "\"transactionDate\":\"" +
                  jsonEscape(current->transactionDate) + "\"";
        result += "}";

        current = current->next;
    }

    result += "],\"total\":" +
              to_string(transactionHistory.getTotalTransactions()) + "}";

    return result;
}

// HANDLE HTTP REQUESTS

void handleRequest(SOCKET client) {
    string request;
    char buffer[4096];

    size_t headerEnd = string::npos;
    size_t contentLength = 0;

    while (headerEnd == string::npos) {
        int received = recv(client, buffer, sizeof(buffer), 0);

        if (received <= 0) return;

        request.append(buffer, received);
        headerEnd = request.find("\r\n\r\n");

        if (request.size() > 100000) return;
    }

    string headers = request.substr(0, headerEnd + 2);
    istringstream headerStream(headers);

    string method, path, version;
    headerStream >> method >> path >> version;
    string query;
    size_t queryPos = path.find('?');
    if (queryPos != string::npos) {
        query = path.substr(queryPos + 1);
        path = path.substr(0, queryPos);
    }

    size_t lengthPos = headers.find("Content-Length:");

    if (lengthPos == string::npos) {
        lengthPos = headers.find("content-length:");
    }

    if (lengthPos != string::npos) {
        size_t colon = headers.find(':', lengthPos);

        try {
            contentLength = static_cast<size_t>(
                stoul(headers.substr(colon + 1))
            );
        }
        catch (...) {
            sendResponse(
                client, 400, "application/json",
                "{\"success\":false,\"message\":\"Invalid content length\"}"
            );
            return;
        }
    }

    if (contentLength > 1000000) {
        sendResponse(
            client, 400, "application/json",
            "{\"success\":false,\"message\":\"Request too large\"}"
        );
        return;
    }

    size_t bodyStart = headerEnd + 4;

    while (request.size() - bodyStart < contentLength) {
        int received = recv(client, buffer, sizeof(buffer), 0);

        if (received <= 0) return;

        request.append(buffer, received);
    }

    string body = request.substr(bodyStart, contentLength);

    cout << method << " " << path << endl;

    if (method == "OPTIONS") {
        sendResponse(client, 200, "text/plain", "");
        return;
    }

    // BACKEND STATUS

    if (method == "GET" && path == "/api/status") {
        string response =
            "{\"success\":true,"
            "\"message\":\"Food Rescue backend is running\","
            "\"application\":\"Food Rescue and Waste Management System\","
            "\"port\":8080}";

        sendResponse(client, 200, "application/json", response);
        return;
    }

    if (method == "GET" && path == "/api/dashboard") {
        sendResponse(client, 200, "application/json", dashboardJson());
        return;
    }

    if (method == "GET" && path == "/api/organizations") {
        sendResponse(client, 200, "application/json", organizationsJson());
        return;
    }


    // GET DONATIONS

    if (method == "GET" && path == "/api/donations") {
        sendResponse(client, 200, "application/json", donationsJson(queryValue(query, "search"), queryValue(query, "sort")));
        return;
    }

    // GET EXPIRY PRIORITY

    if (method == "GET" && path == "/api/priority") {
        sendResponse(client, 200, "application/json", priorityJson());
        return;
    }

    // GET FOOD REQUESTS

    if (method == "GET" && path == "/api/requests") {
        sendResponse(client, 200, "application/json", requestsJson());
        return;
    }

    // GET TRANSACTION HISTORY

    if (method == "GET" && path == "/api/transactions") {
        sendResponse(
            client,
            200,
            "application/json",
            transactionsJson()
        );
        return;
    }

    // ADD FOOD REQUEST

    if (method == "POST" && path == "/api/requests") {
        int donationId = static_cast<int>(
            getJsonNumber(body, "donationId")
        );

        string organization =
            getJsonString(body, "organization");

        double quantity =
            getJsonNumber(body, "requestedQuantity");

        Donation* donation =
            donationHashTable.search(donationId);

        if (donationId <= 0 ||
            donation == nullptr ||
            organization.empty() ||
            !isfinite(quantity) || quantity <= 0) {

            sendResponse(
                client,
                400,
                "application/json",
                "{\"success\":false,\"message\":\"Invalid request. Check donation ID, organization and quantity.\"}"
            );
            return;
        }

        if (donation->status == "Expired" ||
            donation->status == "Fully Allocated" ||
            donation->remainingQuantity <= 0 ||
            quantity > donation->remainingQuantity) {

            sendResponse(
                client,
                400,
                "application/json",
                "{\"success\":false,\"message\":\"This donation does not have enough available food.\"}"
            );
            return;
        }

        requestQueue.enqueue(
            nextRequestId,
            donationId,
            organization,
            quantity
        );

        if (!saveRequests()) {
            requestQueue.removeLast();
            sendResponse(client, 500, "application/json",
                "{\"success\":false,\"message\":\"Could not save pending request. Request was not added.\"}");
            return;
        }

        string response =
            "{\"success\":true,"
            "\"message\":\"Food request added to queue\","
            "\"requestId\":" +
            to_string(nextRequestId) + "}";

        nextRequestId++;

        cout << "Request added to queue." << endl;

        sendResponse(client, 201, "application/json", response);
        return;
    }

    // PROCESS OLDEST REQUEST AND SAVE TRANSACTION

    if (method == "POST" && path == "/api/requests/process") {
        FoodRequest pendingRequest;

        if (!requestQueue.peek(pendingRequest)) {
            sendResponse(
                client,
                400,
                "application/json",
                "{\"success\":false,\"message\":\"No pending requests to process.\"}"
            );
            return;
        }

        Donation* donation =
            donationHashTable.search(pendingRequest.donationId);

        if (donation == nullptr) {
            sendResponse(
                client,
                400,
                "application/json",
                "{\"success\":false,\"message\":\"Donation not found. Request remains in queue.\"}"
            );
            return;
        }

        if (pendingRequest.requestedQuantity <= 0 ||
            pendingRequest.requestedQuantity >
                donation->remainingQuantity + 0.000001 ||
            donation->status == "Expired" ||
            donation->status == "Fully Allocated") {

            sendResponse(
                client,
                400,
                "application/json",
                "{\"success\":false,\"message\":\"Insufficient available food. Request remains in queue.\"}"
            );
            return;
        }

        double oldRemainingQuantity =
            donation->remainingQuantity;

        string oldStatus = donation->status;

        donation->remainingQuantity -=
            pendingRequest.requestedQuantity;

        if (donation->remainingQuantity < 0.000001) {
            donation->remainingQuantity = 0;
        }

        if (donation->remainingQuantity == 0) {
            donation->status = "Fully Allocated";
        }
        else {
            donation->status = "Partially Allocated";
        }

        // FIRST SAVE UPDATED DONATION

        if (!saveDonations()) {
            donation->remainingQuantity = oldRemainingQuantity;
            donation->status = oldStatus;

            sendResponse(
                client,
                500,
                "application/json",
                "{\"success\":false,\"message\":\"Could not save allocation. Request remains in queue.\"}"
            );
            return;
        }

        // CREATE TRANSACTION RECORD

        transactionHistory.addTransaction(
            nextTransactionId,
            pendingRequest.requestId,
            donation->id,
            pendingRequest.organization,
            donation->foodName,
            pendingRequest.requestedQuantity,
            getCurrentDate()
        );

        // SAVE TRANSACTION HISTORY

        if (!saveTransactions()) {
            transactionHistory.removeLastTransaction();

            donation->remainingQuantity = oldRemainingQuantity;
            donation->status = oldStatus;

            bool rollbackSaved = saveDonations();

            cout << "[ALLOCATION] Transaction saving failed."
                 << endl;

            if (!rollbackSaved) {
                cerr << "[CRITICAL] Donation rollback could not "
                     << "be saved to CSV." << endl;
            }

            sendResponse(
                client,
                500,
                "application/json",
                "{\"success\":false,\"message\":\"Transaction could not be saved. Allocation rolled back.\"}"
            );
            return;
        }

        // SAVE THE QUEUE WITHOUT ITS OLDEST REQUEST BEFORE COMMITTING DEQUEUE
        if (!saveRequests(true)) {
            transactionHistory.removeLastTransaction();
            saveTransactions();
            donation->remainingQuantity = oldRemainingQuantity;
            donation->status = oldStatus;
            saveDonations();
            sendResponse(client, 500, "application/json",
                "{\"success\":false,\"message\":\"Could not update pending request storage. Allocation rolled back.\"}");
            return;
        }

        // REMOVE REQUEST ONLY AFTER BOTH SAVES SUCCEED

        FoodRequest processedRequest;

        if (!requestQueue.dequeue(processedRequest)) {
            cerr << "[CRITICAL] Could not dequeue processed request."
                 << endl;

            sendResponse(
                client,
                500,
                "application/json",
                "{\"success\":false,\"message\":\"Allocation saved, but request removal failed. Check transaction history before retrying.\"}"
            );
            return;
        }

        nextTransactionId++;

        cout << "[SUCCESS] Food allocated." << endl;
        cout << "[SUCCESS] Transaction saved." << endl;

        string response =
            "{\"success\":true,"
            "\"message\":\"Food allocated successfully\","
            "\"requestId\":" +
            to_string(processedRequest.requestId) + ","
            "\"donationId\":" +
            to_string(donation->id) + ","
            "\"organization\":\"" +
            jsonEscape(processedRequest.organization) + "\","
            "\"allocatedQuantity\":" +
            to_string(processedRequest.requestedQuantity) + ","
            "\"remainingQuantity\":" +
            to_string(donation->remainingQuantity) + ","
            "\"donationStatus\":\"" +
            jsonEscape(donation->status) + "\","
            "\"transactionId\":" +
            to_string(nextTransactionId - 1) + "}";

        sendResponse(client, 200, "application/json", response);
        return;
    }

    // REGISTER NEW DONATION

    if (method == "POST" && path == "/api/donations") {
        Donation donation;

        donation.foodName =
            getJsonString(body, "foodName");

        donation.category =
            getJsonString(body, "category");

        donation.quantity =
            getJsonNumber(body, "quantity");

        donation.remainingQuantity = donation.quantity;

        donation.expiryDate =
            getJsonString(body, "expiryDate");

        donation.provider =
            getJsonString(body, "provider");

        donation.location =
            getJsonString(body, "location");

        if (donation.foodName.empty() ||
            donation.category.empty() ||
            donation.provider.empty() ||
            donation.location.empty() ||
            donation.expiryDate.empty() ||
            !isfinite(donation.quantity) || donation.quantity <= 0 ||
            donation.expiryDate < getCurrentDate()) {

            sendResponse(
                client,
                400,
                "application/json",
                "{\"success\":false,\"message\":\"Please provide all required fields and a valid quantity.\"}"
            );
            return;
        }

        donation.id = nextDonationId++;
        donation.status = "Available";

        donationList.addDonation(donation);

        Donation* addedDonation =
            donationList.searchDonation(donation.id);

        if (addedDonation == nullptr ||
            !donationHashTable.insert(
                addedDonation->id,
                addedDonation
            )) {

            sendResponse(
                client,
                500,
                "application/json",
                "{\"success\":false,\"message\":\"Could not index the new donation.\"}"
            );
            return;
        }

        if (!saveDonations()) {
            sendResponse(
                client,
                500,
                "application/json",
                "{\"success\":false,\"message\":\"Donation could not be saved to the data file.\"}"
            );
            return;
        }

        string response =
            "{\"success\":true,"
            "\"message\":\"Donation registered successfully\","
            "\"donationId\":" +
            to_string(donation.id) + "}";

        sendResponse(client, 201, "application/json", response);
        return;
    }

    // SERVE FRONTEND

    if (method == "GET") {
        string filePath;

        if (path == "/" || path == "/index.html") {
            filePath = "frontend/index.html";
        }
        else if (path == "/css/style.css") {
            filePath = "frontend/css/style.css";
        }
        else if (path == "/js/app.js") {
            filePath = "frontend/js/app.js";
        }

        if (!filePath.empty()) {
            string content = readFile(filePath);

            if (!content.empty()) {
                sendResponse(
                    client,
                    200,
                    getContentType(filePath),
                    content
                );
            }
            else {
                sendResponse(
                    client,
                    404,
                    "text/plain",
                    "File not found"
                );
            }

            return;
        }
    }

    sendResponse(
        client,
        404,
        "application/json",
        "{\"success\":false,\"message\":\"Endpoint not found\"}"
    );
}

// MAIN FUNCTION

int main() {
    loadDonations();
    loadTransactions();
    loadRequests();

    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "Winsock initialization failed." << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(
        serverSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)
    ) == SOCKET_ERROR) {

        cout << "Port binding failed. Check whether another server is running."
             << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cout << "Server listening failed." << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "========================================" << endl;
    cout << " FOOD RESCUE BACKEND SERVER" << endl;
    cout << "========================================" << endl;
    cout << "Server running at http://localhost:"
         << PORT << endl;
    cout << "Donation Linked List connected." << endl;
    cout << "Donation Hash Table connected." << endl;
    cout << "Expiry Priority Min-Heap connected." << endl;
    cout << "Food Request FIFO Queue connected." << endl;
    cout << "Transaction History Linked List connected." << endl;
    cout << "Actual food allocation enabled." << endl;
    cout << "Permanent donation CSV storage enabled." << endl;
    cout << "Permanent transaction CSV storage enabled." << endl;
    cout << "Permanent pending request CSV storage enabled." << endl;
    cout << "Waiting for requests..." << endl;

    while (true) {
        SOCKET client = accept(
            serverSocket,
            nullptr,
            nullptr
        );

        if (client != INVALID_SOCKET) {
            handleRequest(client);
            closesocket(client);
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
