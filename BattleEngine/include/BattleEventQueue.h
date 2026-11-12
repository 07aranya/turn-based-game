#ifndef BATTLE_EVENT_QUEUE_H
#define BATTLE_EVENT_QUEUE_H

#include <string>

// FIFO queue for battle events/messages.
// Events are processed in exactly the order in which they were generated.
struct BattleEvent {
    std::string message;
};

class BattleEventQueue {
private:
    struct Node {
        BattleEvent data;
        Node* next;
        Node(const BattleEvent& event) : data(event), next(nullptr) {}
    };

    Node* frontNode;
    Node* rearNode;
    int count;

public:
    BattleEventQueue() : frontNode(nullptr), rearNode(nullptr), count(0) {}

    ~BattleEventQueue() { clear(); }

    void enqueue(const BattleEvent& event) {
        Node* newNode = new Node(event);

        if (rearNode) {
            rearNode->next = newNode;
        } else {
            frontNode = newNode;
        }

        rearNode = newNode;
        ++count;
    }

    bool empty() const { return frontNode == nullptr; }

    BattleEvent dequeue() {
        if (empty()) return {""};

        Node* oldFront = frontNode;
        BattleEvent event = oldFront->data;

        frontNode = oldFront->next;
        if (!frontNode) rearNode = nullptr;

        delete oldFront;
        --count;
        return event;
    }

    const BattleEvent* front() const {
        return frontNode ? &frontNode->data : nullptr;
    }

    int size() const { return count; }

    void clear() {
        while (!empty()) dequeue();
    }
};

#endif // BATTLE_EVENT_QUEUE_H
