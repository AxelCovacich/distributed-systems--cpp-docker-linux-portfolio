#ifndef ALGORITHMS_HPP
#define ALGORITHMS_HPP

#include "graph.hpp"
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

typedef uint32_t BitMask;

struct Result {

    bool success;
    string algorithm;
    double executionTime;
    int numberOfNodes;
    int numberOfEdges;
    string timeStamp;
    string errorMessage;
    // bellman ford
    string sourceNode;
    map<string, double> distances;
    // ford fulkerson
    string sinkNode;
    double maxFlow;
};

struct FlowEdge {
    size_t targetIndex;
    size_t reverseIndex; // Index of the reverse edge in the target node's adjacency list
    double capacity;
};

struct BFSParentInfo {
    int parentIndex;
    int edgeIndex; // Index of the edge in the parent's adjacency list
};

// Cell structure to store paths as bitmasks for the Kaufmann-Malgrange algorithm
// Each cell represents a node in the graph and contains a list of paths (as bitmasks) that can be used to reach that
// node
struct Cell {
    vector<BitMask> paths; // List of paths represented as bitmasks
};

class Algorithms {
  public:
    Algorithms(shared_ptr<Graph> graph);
    Result runBellmanFord(string sourceNode);
    Result runFordFulkerson(string sourceNode, string sinkNode);
    Result runKaufmannMalgrange();

  private:
    shared_ptr<Graph> m_graph;
    bool BFS(size_t sourceIndex, size_t sinkIndex, vector<vector<FlowEdge>> &residualGraph,
             vector<BFSParentInfo> &parent);
    bool kaufmannMethod(vector<Cell> &Matrix1, size_t Nodes);
};

#endif // ALGORITHMS_HPP