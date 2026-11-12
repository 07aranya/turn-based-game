#ifndef ACTION_STACK_H
#define ACTION_STACK_H

#include <string>
#include <vector>

// LIFO stack used to keep the battle's action history.
// The most recent action is always available first.
struct ActionRecord {
    std::string actor;
    std::string action;
    std::string target;
    int damage = 0;
    int healing = 0;
};

class ActionStack {
private:
    struct Node {
        ActionRecord data;
        Node* next;
        Node(const ActionRecord& record, Node* nextNode = nullptr)
            : data(record), next(nextNode) {}
    };

    Node* topNode;
    int count;

public:
    ActionStack() : topNode(nullptr), count(0) {}

    ~ActionStack() { clear(); }

    void push(const ActionRecord& record) {
        topNode = new Node(record, topNode);
        ++count;
    }

    bool empty() const { return topNode == nullptr; }

    const ActionRecord* top() const {
        return topNode ? &topNode->data : nullptr;
    }

    ActionRecord pop() {
        if (empty()) return {"", "", ""};

        Node* oldTop = topNode;
        ActionRecord record = oldTop->data;
        topNode = oldTop->next;
        delete oldTop;
        --count;
        return record;
    }

    int size() const { return count; }

    std::vector<ActionRecord> newestFirst() const {
        std::vector<ActionRecord> records;
        for (Node* node = topNode; node; node = node->next) records.push_back(node->data);
        return records;
    }

    void clear() {
        while (!empty()) pop();
    }
};

#endif // ACTION_STACK_H
