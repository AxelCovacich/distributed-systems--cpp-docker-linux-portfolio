#include "algorithms.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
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
        return Result{false, "Bellman-Ford", 0.0, 0, 0, "", "Source node is invalid.", sourceNode, {}};
    }

    struct validEdges {
        size_t sourceIndex;
        size_t targetIndex;
        double weight;
    };
    vector<validEdges> validEdgesList;           // List to store valid edges for Bellman-Ford algorithm
    unordered_map<size_t, size_t> localIndexmap; // Map to store re-indexed node indices for Bellman-Ford algorithm
    // Implementation of the Bellman-Ford algorithm will go here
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
                      {}};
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
        return Result{
            false, "Bellman-Ford", 0.0, (int)markets.size(), 0, "", "No valid edges found in the graph.", sourceNode,
            {}};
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
                      {}};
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