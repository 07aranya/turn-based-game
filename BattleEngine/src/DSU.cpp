#include "DSU.h"

DSU::DSU(int n) {
    reset(n);
}

void DSU::reset(int n) {
    parent.resize(n);
    rank.assign(n, 0);
    setSize.assign(n, 1);
    numSets = n;
    for (int i = 0; i < n; ++i) {
        parent[i] = i;
    }
}

int DSU::find(int i) {
    if (parent[i] == i) return i;
    // Path compression: set parent directly to representative root
    return parent[i] = find(parent[i]);
}

bool DSU::unite(int i, int j) {
    int rootI = find(i);
    int rootJ = find(j);

    if (rootI == rootJ) return false;

    // Union by rank: attach smaller depth tree to larger depth tree
    if (rank[rootI] < rank[rootJ]) {
        parent[rootI] = rootJ;
        setSize[rootJ] += setSize[rootI];
    } else {
        parent[rootJ] = rootI;
        setSize[rootI] += setSize[rootJ];
        if (rank[rootI] == rank[rootJ]) {
            rank[rootI]++;
        }
    }

    numSets--;
    return true;
}

bool DSU::connected(int i, int j) {
    return find(i) == find(j);
}

int DSU::getSetSize(int i) {
    return setSize[find(i)];
}
