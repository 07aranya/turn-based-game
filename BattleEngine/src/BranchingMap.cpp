#include "BranchingMap.h"
#include <algorithm>
#include <limits>
#include <queue>

BranchingMap::BranchingMap() {
    generateProceduralMap();
}

void BranchingMap::generateProceduralMap() {
    nodes.clear();

    // Floor 0: Starting Shrine
    MapNode start;
    start.id = 0;
    start.floor = 0;
    start.type = RoomType::START;
    start.name = "Sanctuary Gateway";
    start.dangerWeight = 0;
    start.cleared = true;
    start.outgoingEdges = {1, 2};
    nodes.push_back(start);

    // Floor 1: Choice of Outpost or Whispering Woods
    MapNode n1;
    n1.id = 1;
    n1.floor = 1;
    n1.type = RoomType::BATTLE;
    n1.name = "Frontier Outpost";
    n1.dangerWeight = 2;
    n1.outgoingEdges = {3, 4};
    nodes.push_back(n1);

    MapNode n2;
    n2.id = 2;
    n2.floor = 1;
    n2.type = RoomType::MYSTERY;
    n2.name = "Whispering Grove";
    n2.dangerWeight = 1;
    n2.outgoingEdges = {4, 5};
    nodes.push_back(n2);

    // Floor 2: Crossroads (Battle, Rest, or Skirmish)
    MapNode n3;
    n3.id = 3;
    n3.floor = 2;
    n3.type = RoomType::BATTLE;
    n3.name = "Ruined Barracks";
    n3.dangerWeight = 3;
    n3.outgoingEdges = {6};
    nodes.push_back(n3);

    MapNode n4;
    n4.id = 4;
    n4.floor = 2;
    n4.type = RoomType::REST;
    n4.name = "Ancient Campfire";
    n4.dangerWeight = 0;
    n4.outgoingEdges = {6, 7};
    nodes.push_back(n4);

    MapNode n5;
    n5.id = 5;
    n5.floor = 2;
    n5.type = RoomType::BATTLE;
    n5.name = "Sunken Hollow";
    n5.dangerWeight = 3;
    n5.outgoingEdges = {7};
    nodes.push_back(n5);

    // Floor 3: Approaches to Mini-Boss
    MapNode n6;
    n6.id = 6;
    n6.floor = 3;
    n6.type = RoomType::BATTLE;
    n6.name = "Iron Gate Rampart";
    n6.dangerWeight = 4;
    n6.outgoingEdges = {8}; // Both converge to Mini-Boss
    nodes.push_back(n6);

    MapNode n7;
    n7.id = 7;
    n7.floor = 3;
    n7.type = RoomType::ELITE;
    n7.name = "Warden's Gauntlet";
    n7.dangerWeight = 6;
    n7.outgoingEdges = {8};
    nodes.push_back(n7);

    // Floor 4: Mini-Boss Chamber (Fight 4)
    MapNode n8;
    n8.id = 8;
    n8.floor = 4;
    n8.type = RoomType::MINI_BOSS;
    n8.name = "Grand Spire Throne [MINI-BOSS]";
    n8.dangerWeight = 8;
    n8.outgoingEdges = {9, 10};
    nodes.push_back(n8);

    // Floor 5: Post-Boss Choice (Rest or Treasury)
    MapNode n9;
    n9.id = 9;
    n9.floor = 5;
    n9.type = RoomType::REST;
    n9.name = "Crystal Springs";
    n9.dangerWeight = 0;
    n9.outgoingEdges = {11, 12};
    nodes.push_back(n9);

    MapNode n10;
    n10.id = 10;
    n10.floor = 5;
    n10.type = RoomType::BATTLE;
    n10.name = "Desolate Battlefield";
    n10.dangerWeight = 5;
    n10.outgoingEdges = {12, 13};
    nodes.push_back(n10);

    // Floor 6: High danger paths
    MapNode n11;
    n11.id = 11;
    n11.floor = 6;
    n11.type = RoomType::BATTLE;
    n11.name = "Obsidian Courtyard";
    n11.dangerWeight = 6;
    n11.outgoingEdges = {14};
    nodes.push_back(n11);

    MapNode n12;
    n12.id = 12;
    n12.floor = 6;
    n12.type = RoomType::ELITE;
    n12.name = "Chamber of Shadows [ELITE]";
    n12.dangerWeight = 9;
    n12.outgoingEdges = {14, 15};
    nodes.push_back(n12);

    MapNode n13;
    n13.id = 13;
    n13.floor = 6;
    n13.type = RoomType::MYSTERY;
    n13.name = "Forgotten Vault";
    n13.dangerWeight = 2;
    n13.outgoingEdges = {15};
    nodes.push_back(n13);

    // Floor 7: Pre-Final Boss Preparations
    MapNode n14;
    n14.id = 14;
    n14.floor = 7;
    n14.type = RoomType::REST;
    n14.name = "Final Sanctuary";
    n14.dangerWeight = 0;
    n14.outgoingEdges = {16};
    nodes.push_back(n14);

    MapNode n15;
    n15.id = 15;
    n15.floor = 7;
    n15.type = RoomType::BATTLE;
    n15.name = "The Crucible";
    n15.dangerWeight = 7;
    n15.outgoingEdges = {16};
    nodes.push_back(n15);

    // Floor 8: Final Boss Chamber (Fight 8)
    MapNode n16;
    n16.id = 16;
    n16.floor = 8;
    n16.type = RoomType::FINAL_BOSS;
    n16.name = "Astral Apex [FINAL BOSS]";
    n16.dangerWeight = 12;
    n16.outgoingEdges = {};
    nodes.push_back(n16);

    currentNodeId = 0;
}

const MapNode* BranchingMap::getCurrentNode() const {
    return getNode(currentNodeId);
}

const MapNode* BranchingMap::getNode(int id) const {
    if (id >= 0 && id < static_cast<int>(nodes.size())) {
        return &nodes[id];
    }
    return nullptr;
}

std::vector<int> BranchingMap::getAvailableNextRooms() const {
    const MapNode* curr = getCurrentNode();
    if (curr) {
        return curr->outgoingEdges;
    }
    return {};
}

bool BranchingMap::advanceToRoom(int nextNodeId) {
    const MapNode* curr = getCurrentNode();
    if (!curr) return false;

    const auto& edges = curr->outgoingEdges;
    if (std::find(edges.begin(), edges.end(), nextNodeId) != edges.end()) {
        currentNodeId = nextNodeId;
        if (currentNodeId >= 0 && currentNodeId < static_cast<int>(nodes.size())) {
            nodes[currentNodeId].cleared = true;
        }
        return true;
    }
    return false;
}

// BFS traversal: finds all nodes reachable from startNodeId
std::vector<int> BranchingMap::getReachableNodes(int startNodeId) const {
    std::vector<int> reachable;
    std::vector<bool> visited(nodes.size(), false);
    std::queue<int> q;

    if (startNodeId < 0 || startNodeId >= static_cast<int>(nodes.size())) {
        return reachable;
    }

    q.push(startNodeId);
    visited[startNodeId] = true;

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        reachable.push_back(u);

        if (u < static_cast<int>(nodes.size())) {
            for (int v : nodes[u].outgoingEdges) {
                if (v >= 0 && v < static_cast<int>(nodes.size()) && !visited[v]) {
                    visited[v] = true;
                    q.push(v);
                }
            }
        }
    }

    return reachable;
}

// Dijkstra's Algorithm for safest path (lowest total danger weight)
std::pair<int, std::vector<int>> BranchingMap::dijkstraSafestPath(int startNodeId, int targetNodeId) const {
    const int INF = std::numeric_limits<int>::max();
    std::vector<int> dist(nodes.size(), INF);
    std::vector<int> prev(nodes.size(), -1);

    // Min-heap pair: (distance, nodeId)
    using PII = std::pair<int, int>;
    std::priority_queue<PII, std::vector<PII>, std::greater<PII>> pq;

    if (startNodeId < 0 || startNodeId >= static_cast<int>(nodes.size()) ||
        targetNodeId < 0 || targetNodeId >= static_cast<int>(nodes.size())) {
        return {INF, {}};
    }

    dist[startNodeId] = nodes[startNodeId].dangerWeight;
    pq.push({dist[startNodeId], startNodeId});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        if (d > dist[u]) continue;
        if (u == targetNodeId) break;

        for (int v : nodes[u].outgoingEdges) {
            int weight = nodes[v].dangerWeight;
            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                prev[v] = u;
                pq.push({dist[v], v});
            }
        }
    }

    if (dist[targetNodeId] == INF) {
        return {INF, {}};
    }

    // Reconstruct path
    std::vector<int> path;
    for (int at = targetNodeId; at != -1; at = prev[at]) {
        path.push_back(at);
    }
    std::reverse(path.begin(), path.end());

    return {dist[targetNodeId], path};
}

std::string BranchingMap::roomTypeToString(RoomType type) {
    switch (type) {
        case RoomType::START:      return "Sanctuary";
        case RoomType::BATTLE:     return "Battle";
        case RoomType::ELITE:      return "Elite Fight";
        case RoomType::REST:       return "Rest Site";
        case RoomType::MYSTERY:    return "Mystery Encounter";
        case RoomType::MINI_BOSS:  return "Mini-Boss";
        case RoomType::FINAL_BOSS: return "Final Boss";
    }
    return "Room";
}
