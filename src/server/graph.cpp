#include "graph.hpp"
#include <limits>

void Graph::addNode(const std::string &node_id, const std::string &name, NodeType type, const std::string &description,
                    const NodeLocation &loc, const std::vector<std::string> &tags, bool secure, bool active,
                    double version) {

    std::unique_lock lock(m_mutex); // Acquire write lock for modifying the graph
    size_t nodeIndex = getOrCreateNodeIndex(node_id);
    m_nodes[nodeIndex].updateNode(name, type, description, loc, tags, secure, active, version);
}

void Graph::addEdge(const std::string &sourceNodeId, const std::string &targetNodeId, ConnectionType connectionType,
                    const std::vector<ConnectionCondition> &conditions, double baseWeight) {

    std::unique_lock lock(m_mutex); // Acquire write lock for modifying the graph
    size_t sourceNodeIdIndex = getOrCreateNodeIndex(sourceNodeId);
    size_t targetNodeIdIndex = getOrCreateNodeIndex(targetNodeId);
    Edge newEdge(targetNodeIdIndex, connectionType, conditions, baseWeight);
    newEdge.edge_weight = calculateEdgeWeight(connectionType, conditions, baseWeight);
    newEdge.edge_capacity = calculateEdgeCapacity(connectionType, conditions, baseWeight);

    m_nodes[sourceNodeIdIndex].connections.push_back(newEdge);
}

size_t Graph::getOrCreateNodeIndex(const std::string &node_id) {
    auto it = m_nodeIdMap.find(node_id);
    if (it != m_nodeIdMap.end()) {
        return it->second;
    }
    // create a empty node with the given node_id and add it to the graph
    Node newNode;
    newNode.node_id = node_id;
    size_t newIndex = m_nodes.size();
    m_nodes.push_back(std::move(newNode));
    m_nodeIdMap[node_id] = newIndex;
    return newIndex;
}

double Graph::getModifierForType(ConnectionType type) {
    switch (type) {
    case ConnectionType::road:
        return 1.0;
    case ConnectionType::rail:
        return 0.7;
    case ConnectionType::trail:
        return 1.3;
    case ConnectionType::tunnel:
        return 1.1;
    case ConnectionType::bridge:
        return 1.4;
    case ConnectionType::waterway:
        return 0.9;
    case ConnectionType::drone:
        return 1.2;
    case ConnectionType::blocked:
        return std::numeric_limits<double>::infinity(); // Impassable
    case ConnectionType::manual:
        return 1.6;
    default:
        return 1.0; // Default modifier for unknown types
    }
}

double Graph::getModifierForCondition(ConnectionCondition condition) {
    switch (condition) {
    case ConnectionCondition::infectedActivity:
        return 0.3;
    case ConnectionCondition::weatherRain:
        return 0.2;
    case ConnectionCondition::foggyVisibility:
        return 0.1;
    case ConnectionCondition::cleared:
        return -0.2;
    case ConnectionCondition::reinforced:
        return -0.3;
    default:
        return 0; // Default modifier for unknown conditions
    }
}

bool Graph::nodeExists(const std::string &node_id) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    return m_nodeIdMap.count(node_id) > 0;
}

const Node *Graph::getNodeByID(const std::string &node_id) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    auto it = m_nodeIdMap.find(node_id);
    if (it != m_nodeIdMap.end()) {
        return &m_nodes[it->second];
    }
    return nullptr; // Node not found
}

const Node *Graph::getNodeByIndex(size_t index) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    if (index < m_nodes.size()) {
        return &m_nodes[index];
    }
    return nullptr; // Index out of bounds
}

size_t Graph::getNumberOfNodes() const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    return m_nodes.size();
}

const std::vector<Edge> &Graph::getConnections(size_t nodeIndex) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    return m_nodes.at(nodeIndex).connections;
}

size_t Graph::getNumConnections(size_t nodeIndex) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    return m_nodes.at(nodeIndex).connections.size();
}

const Edge *Graph::getEdge(size_t sourceIndex, size_t targetIndex) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    const auto &connections = m_nodes.at(sourceIndex).connections;
    for (const auto &edge : connections) {
        if (edge.target_node_id == targetIndex) {
            return &edge;
        }
    }
    return nullptr;
}

double Graph::calculateEdgeWeight(ConnectionType connectionType, const std::vector<ConnectionCondition> &conditions,
                                  double baseWeight) {
    double modifiers = 0;
    for (const auto &condition : conditions) {
        modifiers += (getModifierForCondition(condition)); // Apply condition modifiers additively
    }

    return baseWeight * getModifierForType(connectionType) * (1 + modifiers); // Final weight calculation
}

double Graph::calculateEdgeCapacity(ConnectionType connectionType, const std::vector<ConnectionCondition> &conditions,
                                    double baseWeight) {
    double modifiers = 0;
    for (const auto &condition : conditions) {
        modifiers += (getModifierForCondition(condition)); // Apply condition modifiers additively
    }

    return baseWeight * (1 / getModifierForType(connectionType)) * (1 / (1 + modifiers)); // Final capacity calculation
}

std::optional<size_t> Graph::getNodeIndexByID(const std::string &node_id) const {
    std::shared_lock lock(m_mutex); // Acquire read lock for accessing the graph
    auto it = m_nodeIdMap.find(node_id);
    if (it != m_nodeIdMap.end()) {
        return it->second;
    }
    return std::nullopt; // Return std::nullopt if the node does not exist
}
