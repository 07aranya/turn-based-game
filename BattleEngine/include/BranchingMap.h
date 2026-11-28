#ifndef BRANCHING_MAP_H
#define BRANCHING_MAP_H

#include <cstddef>
#include <string>
#include <vector>

enum class RoomType {
    START,
    BATTLE,
    ELITE,
    REST,
    MYSTERY,
    MINI_BOSS,
    FINAL_BOSS
};

struct MapNode {
    int id = 0;
    int floor = 0; // 0 to 8
    RoomType type = RoomType::BATTLE;
    std::string name;
    int dangerWeight = 1; // Used by Dijkstra for risk calculation
    std::vector<int> outgoingEdges; // Adjacency list for outgoing edges to next floor
    bool cleared = false;
};

// Branching Map System based on Directed Acyclic Graph (DAG)
// Demonstrates:
// - Graph representation via Adjacency Lists
// - Breadth-First Search (BFS) for reachable rooms
// - Dijkstra's Algorithm for safest/shortest path calculation
// - Interactive route choices between combat encounters
class BranchingMap {
private:
    std::vector<MapNode> nodes;
    int currentNodeId = 0;
    static constexpr int TOTAL_FLOORS = 8;

public:
    BranchingMap();

    void generateProceduralMap();

    int getCurrentNodeId() const { return currentNodeId; }
    const MapNode* getCurrentNode() const;
    const MapNode* getNode(int id) const;
    const std::vector<MapNode>& getAllNodes() const { return nodes; }
    int getFloorCount() const { return TOTAL_FLOORS; }

    // BFS: Returns list of node IDs reachable from startNodeId
    std::vector<int> getReachableNodes(int startNodeId) const;

    // Direct next choices available from the current node
    std::vector<int> getAvailableNextRooms() const;

    // Advances player to chosen room ID (if connected)
    bool advanceToRoom(int nextNodeId);

    // Dijkstra's Algorithm: Computes lowest-risk path from startNode to targetNode
    // Returns pair of (minimum total danger weight, path of node IDs)
    std::pair<int, std::vector<int>> dijkstraSafestPath(int startNodeId, int targetNodeId) const;

    static std::string roomTypeToString(RoomType type);
};

#endif // BRANCHING_MAP_H
