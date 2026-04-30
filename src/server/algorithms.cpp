#include "algorithms.hpp"
#include <chrono>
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
            results.distances[markets[i]->node_id] =
                distances[i]; // Map market node IDs to their corresponding distances
        }
    }
    return results;
}

Result Algorithms::runFordFulkerson(string sourceNode, string sinkNode) {
    // Implementation of the Ford-Fulkerson algorithm will go here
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
    cout << "Max Flow: " << maxFlow << endl;
    auto end_time = chrono::high_resolution_clock::now();
    double duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    auto now = chrono::system_clock::now();
    time_t now_c = chrono::system_clock::to_time_t(now);
    stringstream ssTimestamp;
    ssTimestamp << put_time(std::gmtime(&now_c), "%Y-%m-%dT%H:%M:%SZ");
    string timestamp = ssTimestamp.str();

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