
#ifndef EXPIRY_HEAP_H
#define EXPIRY_HEAP_H

#include <iostream>
#include <string>
#include <vector>
#include <utility>

using namespace std;

struct ExpiryNode {
    int donationId;
    string foodName;
    string expiryDate;
    double remainingQuantity;

    ExpiryNode() {
        donationId = 0;
        remainingQuantity = 0;
    }

    ExpiryNode(int id, string food, string date, double quantity) {
        donationId = id;
        foodName = food;
        expiryDate = date;
        remainingQuantity = quantity;
    }
};

class ExpiryMinHeap {
private:
    vector<ExpiryNode> heap;

    void heapifyUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;

            if (heap[parent].expiryDate <= heap[index].expiryDate) {
                break;
            }

            swap(heap[parent], heap[index]);
            index = parent;
        }
    }

    void heapifyDown(int index) {
        int size = static_cast<int>(heap.size());

        while (true) {
            int smallest = index;
            int left = 2 * index + 1;
            int right = 2 * index + 2;

            if (left < size &&
                heap[left].expiryDate < heap[smallest].expiryDate) {
                smallest = left;
            }

            if (right < size &&
                heap[right].expiryDate < heap[smallest].expiryDate) {
                smallest = right;
            }

            if (smallest == index) {
                break;
            }

            swap(heap[index], heap[smallest]);
            index = smallest;
        }
    }

public:
    bool isEmpty() const {
        return heap.empty();
    }

    int getSize() const {
        return static_cast<int>(heap.size());
    }

    void insert(ExpiryNode node) {
        heap.push_back(node);
        heapifyUp(static_cast<int>(heap.size()) - 1);
    }

    ExpiryNode peek() const {
        if (isEmpty()) {
            throw runtime_error("Expiry heap is empty.");
        }

        return heap[0];
    }

    ExpiryNode extractMin() {
        if (isEmpty()) {
            throw runtime_error("Expiry heap is empty.");
        }

        ExpiryNode minimum = heap[0];

        if (heap.size() == 1) {
            heap.pop_back();
            return minimum;
        }

        heap[0] = heap.back();
        heap.pop_back();

        heapifyDown(0);

        return minimum;
    }

    void displayPriorityOrder() {
        ExpiryMinHeap temporary = *this;

        while (!temporary.isEmpty()) {
            ExpiryNode node = temporary.extractMin();

            cout << "Donation ID: " << node.donationId << endl;
            cout << "Food: " << node.foodName << endl;
            cout << "Expiry Date: " << node.expiryDate << endl;
            cout << "Remaining Quantity: "
                 << node.remainingQuantity << endl;
            cout << "------------------------" << endl;
        }
    }
};

#endif
