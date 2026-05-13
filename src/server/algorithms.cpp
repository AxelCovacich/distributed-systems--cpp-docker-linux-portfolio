#include "algorithms.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <vector>

using namespace std;

Algorithms::Algorithms(std::shared_ptr<Graph> graph)
    : m_graph(move(graph)) {
}

Result Algorithms::runBellmanFord(std::string sourceNode) {

    const Node *source = m_graph->getNodeByID(sourceNode);
    if (source == nullptr || !source->is_active || !source->is_secure || !source->is_initialized ||
        source->node_type != NodeType::market) {
        return Result{false, "Bellman-Ford", 0.0, 0, 0, "", "Source node is invalid.", sourceNode, {}, "", 0.0};
    }

    struct validEdges {
        size_t sourceIndex;
        size_t targetIndex;
        double weight;
    };
    vector<validEdges> validEdgesList;           // List to store valid edges for Bellman-Ford algorithm
    unordered_map<size_t, size_t> localIndexmap; // Map to store re-indexed node indices for Bellman-Ford algorithm
    int numberOfNodes = m_graph->getNumberOfNodes();

    // first check all valid nodes
    vector<const Node *> markets;
    auto start_time = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < numberOfNodes; i++) {
        const Node *node = m_graph->getNodeByIndex(i);
        if (node == nullptr || !node->is_active || !node->is_secure || !node->is_initialized ||
            node->node_type != NodeType::market) {
            continue; // Skip invalid nodes and markets only
        }
        markets.push_back(node);
        localIndexmap[i] = markets.size() - 1; // Map original index to new index in the markets vector
    }

    if (markets.size() < 2) {
        return Result{false,
                      "Bellman-Ford",
                      0.0,
                      0,
                      0,
                      "",
                      "There must be at least two valid market nodes in the graph.",
                      sourceNode,
                      {},
                      "",
                      0.0};
    }

    // second check, valid connections for each node
    for (const auto &node : markets) {
        for (const auto &edge : node->connections) {
            const Node *targetNode = m_graph->getNodeByIndex(edge.target_node_id);
            if (targetNode == nullptr || !targetNode->is_active || !targetNode->is_secure ||
                !targetNode->is_initialized || targetNode->node_type != NodeType::market ||
                edge.connection_type == ConnectionType::blocked) {
                continue; // Skip invalid edges and markets only
            }
            auto sourceIndex = m_graph->getNodeIndexByID(node->node_id);
            validEdgesList.push_back({localIndexmap[*sourceIndex], localIndexmap[edge.target_node_id],
                                      edge.edge_weight}); // Store valid edge with re-indexed node indices
        }
    }
    if (validEdgesList.empty()) {
        return Result{false,
                      "Bellman-Ford",
                      0.0,
                      (int)markets.size(),
                      0,
                      "",
                      "No valid edges found in the graph.",
                      sourceNode,
                      {},
                      "",
                      0.0};
    }

    vector<double> distances(markets.size(), numeric_limits<double>::infinity());

    auto sourceIndexOpt = m_graph->getNodeIndexByID(sourceNode);
    if (!sourceIndexOpt.has_value()) {
        return Result{false,
                      "Bellman-Ford",
                      0.0,
                      (int)markets.size(),
                      (int)validEdgesList.size(),
                      "",
                      "Source node not found in the graph.",
                      sourceNode,
                      {},
                      "",
                      0.0};
    }
    size_t startIndex = localIndexmap[*sourceIndexOpt];

    distances[startIndex] = 0.0; // Distance to the source node is always 0

    for (size_t i = 0; i < markets.size(); i++) {
        for (const auto &edge : validEdgesList) {

            if ((distances[edge.sourceIndex] != numeric_limits<double>::infinity()) &&
                (distances[edge.sourceIndex] + edge.weight < distances[edge.targetIndex])) {
                distances[edge.targetIndex] = distances[edge.sourceIndex] + edge.weight; // Relax the edge
            }
        }
    }

    // check for negative cycles
    bool hasNegativeCycle = false;

    for (const auto &edge : validEdgesList) {
        if (distances[edge.sourceIndex] != numeric_limits<double>::infinity() &&
            distances[edge.sourceIndex] + edge.weight < distances[edge.targetIndex]) {
            hasNegativeCycle = true;
            break; // just need to know if there is a negative cycle, no need to find all of them
        }
    }

    auto end_time = chrono::high_resolution_clock::now();
    double duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    auto now = chrono::system_clock::now();
    time_t now_c = chrono::system_clock::to_time_t(now);
    stringstream ssTimestamp;
    ssTimestamp << put_time(std::gmtime(&now_c), "%Y-%m-%dT%H:%M:%SZ");
    string timestamp = ssTimestamp.str();
    // Log the execution time of the algorithm

    Result results;
    results.algorithm = "Bellman-Ford";
    results.executionTime = duration;
    results.timeStamp = timestamp;
    results.sourceNode = sourceNode;
    results.numberOfNodes = markets.size();
    results.numberOfEdges = validEdgesList.size();

    if (hasNegativeCycle) {
        results.errorMessage = "Negative cycle detected in the graph.";
        results.success = false;
    } else {
        results.success = true;
        for (size_t i = 0; i < markets.size(); i++) {
            double distanceRounded = round(distances[i] * 100.0) / 100.0; // Round to 2 decimal places
            results.distances[markets[i]->node_id] =
                distanceRounded; // Map market node IDs to their corresponding distances
        }
    }
    return results;
}

Result Algorithms::runFordFulkerson(string sourceNode, string sinkNode) {

    const Node *source = m_graph->getNodeByID(sourceNode);
    const Node *sink = m_graph->getNodeByID(sinkNode);

    // check if source and sink nodes are valid for the Ford-Fulkerson algorithm
    if (source == nullptr || sink == nullptr || !source->is_active || !sink->is_active || !source->is_secure ||
        !sink->is_secure || !source->is_initialized || !sink->is_initialized ||
        source->node_type != NodeType::fulfillment_center || sink->node_type != NodeType::fulfillment_center) {
        return Result{false, "Ford-Fulkerson", 0.0, 0, 0, "", "Source or sink node is invalid.", sourceNode,
                      {},    sinkNode,         0.0};
    }

    // check for valid nodes
    unordered_map<size_t, size_t> LocalIndexMap; // Map to store re-indexed node indices for Ford-Fulkerson algorithm
    vector<Node> FulfillmentCenters;
    for (size_t i = 0; i < m_graph->getNumberOfNodes(); i++) {
        const Node *node = m_graph->getNodeByIndex(i);
        if (node != nullptr && node->is_active && node->is_secure && node->is_initialized &&
            node->node_type == NodeType::fulfillment_center) {
            FulfillmentCenters.push_back(*node);
            LocalIndexMap[i] =
                FulfillmentCenters.size() - 1; // Map original index to new index in the fulfillment centers vector
        }
    }

    vector<vector<FlowEdge>> residualGraph(
        FulfillmentCenters.size()); // Residual graph represented as an adjacency list of flow edges

    auto start_time = std::chrono::high_resolution_clock::now();

    int edgeCount = 0; // Counter for the number of valid edges added to the residual graph
    for (const auto &node : FulfillmentCenters) {
        for (const auto &edge : node.connections) {
            const Node *targetNode = m_graph->getNodeByIndex(edge.target_node_id);
            if (targetNode != nullptr && targetNode->is_active && targetNode->is_secure && targetNode->is_initialized &&
                targetNode->node_type == NodeType::fulfillment_center &&
                edge.connection_type != ConnectionType::blocked) {

                // get original index from nodes
                auto sourceIndex = m_graph->getNodeIndexByID(node.node_id);
                auto targetIndex = m_graph->getNodeIndexByID(targetNode->node_id);
                // get local index from map
                size_t sourceLocalIndex = LocalIndexMap[*sourceIndex];
                size_t targetLocalIndex = LocalIndexMap[*targetIndex];
                // get reverse index for both source and target in the residual graph
                size_t sourceReverseIndex = residualGraph[sourceLocalIndex].size();
                size_t targetReverseIndex = residualGraph[targetLocalIndex].size();
                // add forward edge and reverse edge to the residual graph
                residualGraph[sourceLocalIndex].push_back(
                    {targetLocalIndex, targetReverseIndex,
                     edge.edge_capacity}); // Add forward edge with capacity equal to the base weight of the connection
                residualGraph[targetLocalIndex].push_back(
                    {sourceLocalIndex, sourceReverseIndex, 0.0}); // Add reverse edge with 0 capacity
                edgeCount++;
            }
        }
    }
    if (edgeCount == 0) {
        return Result{false,
                      "Ford-Fulkerson",
                      0.0,
                      (int)FulfillmentCenters.size(),
                      0,
                      "",
                      "No valid edges found in the graph.",
                      sourceNode,
                      {},
                      sinkNode,
                      0.0};
    }

    vector<BFSParentInfo> parent(residualGraph.size(),
                                 {-1, -1}); // Parent information for BFS, initialized to -1 (indicating no parent)

    auto sourceIndex = m_graph->getNodeIndexByID(sourceNode);
    auto sinkIndex = m_graph->getNodeIndexByID(sinkNode);
    auto sourceLocalIndex = LocalIndexMap[*sourceIndex];
    auto sinkLocalIndex = LocalIndexMap[*sinkIndex];

    double maxFlow = 0.0;

    while (BFS(sourceLocalIndex, sinkLocalIndex, residualGraph, parent)) {
        size_t currentNode = sinkLocalIndex;
        double pathBottleneck = std::numeric_limits<double>::infinity();

        while (currentNode != sourceLocalIndex) {
            size_t previousNode =
                parent[currentNode].parentIndex;           // Get the parent node index from the BFS parent information
            int edgeIndex = parent[currentNode].edgeIndex; // Get the edge index from the BFS parent information
            auto &edge = residualGraph[previousNode][edgeIndex]; // Get the connection from the previous node to the
                                                                 // current node in the residual graph
            pathBottleneck = min(pathBottleneck, edge.capacity); // Update the bottleneck capacity for the current path
            currentNode = previousNode;                          // Move to the parent node as next node to iterate
        }
        // Process the augmenting path found by BFS
        maxFlow += pathBottleneck;

        // loop again for updating the residual graph capacities along the path found by BFS
        currentNode = sinkLocalIndex;

        while (currentNode != sourceLocalIndex) {
            int previousNode = parent[currentNode].parentIndex;
            int edgeIndex = parent[currentNode].edgeIndex;
            auto &edge = residualGraph[previousNode][edgeIndex];
            edge.capacity -= pathBottleneck; // Decrease the capacity of the forward edge by the bottleneck
            auto &reverseEdge = residualGraph[currentNode][edge.reverseIndex];
            reverseEdge.capacity += pathBottleneck; // Increase the capacity of the reverse edge by the bottleneck
            currentNode = previousNode;
        }
        // clean the parent vector for the next BFS iteration
        fill(parent.begin(), parent.end(), BFSParentInfo{-1, -1});
    }
    auto end_time = chrono::high_resolution_clock::now();
    double duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    auto now = chrono::system_clock::now();
    time_t now_c = chrono::system_clock::to_time_t(now);
    stringstream ssTimestamp;
    ssTimestamp << put_time(std::gmtime(&now_c), "%Y-%m-%dT%H:%M:%SZ");
    string timestamp = ssTimestamp.str();
    maxFlow = round(maxFlow * 100.0) / 100.0; // Round max flow to 2 decimal places

    return Result{true,      "Ford-Fulkerson", duration,   int(FulfillmentCenters.size()),
                  edgeCount, timestamp,        "No error", sourceNode,
                  {},        sinkNode,         maxFlow};
}

bool Algorithms::BFS(size_t sourceIndex, size_t sinkIndex, vector<vector<FlowEdge>> &residualGraph,
                     vector<BFSParentInfo> &parent) {
    // Implementation of BFS to find an augmenting path in the residual graph will go here
    vector<bool> visited(residualGraph.size(), false);
    visited[sourceIndex] = true;
    queue<size_t> queue;

    queue.push(sourceIndex);
    while (!queue.empty()) {
        int currentNode = queue.front();
        queue.pop();

        auto &edges = residualGraph[currentNode];
        for (int i = 0; i < int(edges.size()); i++) {
            if (edges[i].capacity > 0 && !visited[edges[i].targetIndex]) {
                visited[edges[i].targetIndex] = true;
                queue.push(edges[i].targetIndex);
                parent[edges[i].targetIndex] = {currentNode,
                                                i}; // Store the parent index and edge index for the target node
                if (edges[i].targetIndex == sinkIndex) {
                    return true; // Found an augmenting path to the sink
                }
            }
        }
    }
    return false;
}

Result Algorithms::runKaufmannMalgrange() {

    // check for valid nodes
    unordered_map<size_t, size_t> LocalIndexMap; // Map to store re-indexed node indices
    vector<Node> FulfillmentCenters;
    for (size_t i = 0; i < m_graph->getNumberOfNodes(); i++) {
        const Node *node = m_graph->getNodeByIndex(i);
        if (node != nullptr && node->is_active && node->is_secure && node->is_initialized &&
            node->node_type == NodeType::fulfillment_center) {
            FulfillmentCenters.push_back(*node);
            LocalIndexMap[i] =
                FulfillmentCenters.size() - 1; // Map original index to new index in the fulfillment centers vector
        }
    }
    size_t Nodes = FulfillmentCenters.size();

    if (Nodes < 2) {
        return Result{false,
                      "Kaufmann-Malgrange",
                      0.0,
                      (int)Nodes,
                      0,
                      "",
                      "Error: There must be at least two valid fulfillment center nodes in the graph.",
                      "",
                      {},
                      "",
                      0.0};
    }
    if (Nodes > 20) {
        return Result{false,
                      "Kaufmann-Malgrange",
                      0.0,
                      (int)Nodes,
                      0,
                      "",
                      "Error: The Kaufmann-Malgrange algorithm is not efficient for graphs with more than 20 nodes.",
                      "",
                      {},
                      "",
                      0.0};
    }
    // flat matrix to store the paths as bitmasks
    vector<Cell> Matrix1(
        FulfillmentCenters.size() *
        FulfillmentCenters
            .size()); // Create a initial N x N matrix of cells, where N is the number of fulfillment centers

    auto now = chrono::system_clock::now();
    time_t now_c = chrono::system_clock::to_time_t(now);
    stringstream ssTimestamp;
    ssTimestamp << put_time(std::gmtime(&now_c), "%Y-%m-%dT%H:%M:%SZ");
    string timestamp = ssTimestamp.str();

    auto start_time = std::chrono::high_resolution_clock::now();

    int edgeCount = 0; // Counter for the number of valid edges added to the residual graph
    for (const auto &node : FulfillmentCenters) {
        for (const auto &edge : node.connections) {
            const Node *targetNode = m_graph->getNodeByIndex(edge.target_node_id);
            if (targetNode != nullptr && targetNode->is_active && targetNode->is_secure && targetNode->is_initialized &&
                targetNode->node_type == NodeType::fulfillment_center &&
                edge.connection_type != ConnectionType::blocked) {

                // get original index from nodes
                auto sourceIndex = m_graph->getNodeIndexByID(node.node_id);
                auto targetIndex = m_graph->getNodeIndexByID(targetNode->node_id);
                // get local index from map
                size_t sourceLocalIndex = LocalIndexMap[*sourceIndex];
                size_t targetLocalIndex = LocalIndexMap[*targetIndex];

                // M1[i][j] = {bitmask} for each valid edge (i,j) in the graph, where M1 is the matrix of cells storing
                // paths as bitmasks M1[0][1] = 11 (binary) means there is a path from node 0 to node 1 that includes
                // nodes 0 and 1 in the path
                Matrix1[sourceLocalIndex * Nodes + targetLocalIndex].paths.push_back(
                    (1 << sourceLocalIndex) |
                    (1 << targetLocalIndex)); // Add the path from source to target as a bitmask in the corresponding
                                              // cell of the matrix
                edgeCount++;
            }
        }
    }

    if (edgeCount == 0) {
        return Result{false,
                      "Kaufmann-Malgrange",
                      0.0,
                      (int)Nodes,
                      0,
                      "",
                      "Error: No valid edges found in the graph.",
                      "",
                      {},
                      "",
                      0.0};
    }

    if (Nodes == 2 && edgeCount >= 1) {
        // Special case for 2 nodes with 1 edge, we can directly return the result without running the algorithm
        return Result{true,
                      "Kaufmann-Malgrange",
                      0.0,
                      int(Nodes),
                      edgeCount,
                      timestamp,
                      "Hamiltonian path found in the graph.",
                      "",
                      {},
                      "",
                      0.0};
    }

    bool hasHamiltonianPath = kaufmannMethod(Matrix1, Nodes);

    auto end_time = chrono::high_resolution_clock::now();
    double duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    string errorMessage =
        hasHamiltonianPath ? "Hamiltonian path found in the graph." : "No Hamiltonian path found in the graph.";

    return Result{true, "Kaufmann-Malgrange", duration, int(Nodes), edgeCount, timestamp, errorMessage, "", {}, "",
                  0.0};
}

bool Algorithms::kaufmannMethod(vector<Cell> &Matrix1, size_t Nodes) {

    vector<Cell> MCurrent(Nodes * Nodes); // Create a second N x N matrix of cells for the iterative updates
    vector<Cell> MNext(
        Nodes * Nodes); // Create a third N x N matrix of cells to store the previous iteration's paths for comparison

    MCurrent = Matrix1; // Initialize MCurrent with the initial paths from Matrix1

    for (size_t paths = 2; paths < Nodes;
         paths++) {                          // Iterate through path lengths from 2 to the number of nodes in the graph
        for (size_t i = 0; i < Nodes; i++) { // origin node index
            for (size_t k = 0; k < Nodes; k++) { // current path end node index
                if (i == k || MCurrent[i * Nodes + k].paths.empty()) {
                    continue; // Skip self-loops, i->k empty? if empty skip
                }
                for (size_t j = 0; j < Nodes; j++) { // k->j unitary length path from base matrix
                    if (j == k || Matrix1[k * Nodes + j].paths.empty()) {
                        continue; // Skip k->k paths, k->j empty? if empty skip
                    }

                    for (BitMask pathik :
                         MCurrent[i * Nodes + k]
                             .paths) { // Iterate through all paths from node i to node k in current matrix

                        // path i->k already visited node j? check bit j in bitmask
                        if (!(pathik & (1 << j))) {
                            // create a new path i->k->j by combining the path from i to k with the path from k to j
                            BitMask newPath = pathik | (1 << j);

                            MNext[i * Nodes + j].paths.push_back(
                                newPath); // Add the new path from i to j to MNext for the next iteration
                            // check if the new path include all nodes, if yes we found a Hamiltonian path and can
                            // return true
                            if (newPath == static_cast<BitMask>(1 << Nodes) - 1) {
                                return true;
                            }
                        }
                    }
                }
            }
        }
        // Remove duplicate paths in MNext and prepare for the next iteration
        for (auto &cell : MNext) {

            std::sort(cell.paths.begin(), cell.paths.end());
            cell.paths.erase(std::unique(cell.paths.begin(), cell.paths.end()), cell.paths.end());
        }
        MCurrent.swap(MNext); // Update MCurrent with the new paths found in MNext

        for (auto &cell : MNext) {
            cell.paths.clear(); // Clear MNext for the next iteration
        }
    }
    return false;
}