#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

// Graph data structures for representing nodes and their relationships
struct NodeLocation {
    double latitude;
    double longitude;
};

enum class NodeType { fulfillment_center, market };

enum class ConnectionType { road, rail, trail, tunnel, bridge, waterway, drone, blocked, manual };

enum class ConnectionCondition { infectedActivity, weatherRain, foggyVisibility, cleared, reinforced };

struct Edge {
    size_t target_node_id; // ID of the target node. size_t to faster lookups in the graph
    ConnectionType connection_type;
    std::vector<ConnectionCondition> connection_conditions;
    double base_weight;   // Base weight for the connection, which can be modified based on conditions
    double edge_weight;   // Calculated weight for the edge based on type and conditions
    double edge_capacity; // Capacity for flow algorithms, initialized to base weight or modified based on conditions

    // Constructor to initialize an edge with the given parameters
    Edge(size_t targetNodeId, ConnectionType type, const std::vector<ConnectionCondition> &conditions, double weight)
        : target_node_id(targetNodeId)
        , connection_type(type)
        , connection_conditions(conditions)
        , base_weight(weight) {
    }
};

struct Node {
    std::string node_id;
    std::string node_name;
    NodeType node_type;
    std::string node_description;
    NodeLocation location;
    std::vector<std::string> node_tags;
    bool is_secure;
    bool is_active;
    std::vector<Edge> connections;
    double version;
    bool is_initialized;

    // Constructor to initialize placeholder node with default values
    Node()
        : is_secure(false)
        , is_active(false)
        , is_initialized(false) {
    }

    // Method to update the node information and mark it as initialized
    void updateNode(const std::string &name, NodeType type, const std::string &description, const NodeLocation &loc,
                    const std::vector<std::string> &tags, bool secure, bool active, double ver) {
        this->node_name = name;
        this->node_type = type;
        this->node_description = description;
        this->location = loc;
        this->node_tags = tags;
        this->is_secure = secure;
        this->is_active = active;
        this->version = ver;
        this->is_initialized = true; // Mark the node as initialized after updating its information
    }
};

/** @class Graph
 * @brief Represents a graph structure to model nodes and their connections.
 *
 * The Graph class manages a collection of nodes and their relationships (edges).
 * It provides methods to add nodes and edges to the graph.
 */
class Graph {
  public:
    /** @brief Create and add a node to the graph.
     * @param node_id The ID of the node.
     * @param name The name of the node.
     * @param type The type of the node.
     * @param description The description of the node.
     * @param loc The location of the node.
     * @param tags The tags associated with the node.
     * @param secure Whether the node is secure.
     * @param active Whether the node is active.
     * @param version The version of the node.
     */
    void addNode(const std::string &node_id, const std::string &name, NodeType type, const std::string &description,
                 const NodeLocation &loc, const std::vector<std::string> &tags, bool secure, bool active,
                 double version);

    /** @brief Create and add an edge to the graph.
     * @param sourceNodeId The ID of the source node.
     * @param targetNodeId The ID of the target node.
     * @param connectionType The type of the connection.
     * @param conditions The conditions associated with the connection.
     * @param baseWeight The base weight of the connection.
     */
    void addEdge(const std::string &sourceNodeId, const std::string &targetNodeId, ConnectionType connectionType,
                 const std::vector<ConnectionCondition> &conditions, double baseWeight);

    /** @brief Get the modifier for a given connection type.
     * @param type The connection type.
     * @return The modifier for the connection type.
     */
    static double getModifierForType(ConnectionType type);

    /** @brief Get the modifier for a given connection condition.
     * @param condition The connection condition.
     * @return The modifier for the connection condition.
     */
    static double getModifierForCondition(ConnectionCondition condition);

    /** @brief Check if a node with the given ID exists in the graph.
     * @param node_id The ID of the node to check.
     * @return True if the node exists, false otherwise.
     */
    bool nodeExists(const std::string &node_id) const;

    /** @brief Get a pointer to a node with the given ID.
     * @param node_id The ID of the node to retrieve.
     * @return A pointer to the node if it exists, nullptr otherwise.
     */
    const Node *getNodeByID(const std::string &node_id) const;

    /** @brief Get a pointer to a node at the given index.
     * @param index The index of the node to retrieve.
     * @return A pointer to the node if the index is valid, nullptr otherwise.
     */
    const Node *getNodeByIndex(size_t index) const;

    /** @brief Get the number of nodes in the graph.
     * @return The number of nodes in the graph.
     */
    size_t getNumberOfNodes() const;

    /** @brief Get the adjacency list (connections) for a given node index.
     * @param nodeIndex The index of the node whose connections to retrieve.
     * @return A reference to the vector of edges (connections) for the specified node.
     */
    const std::vector<Edge> &getConnections(size_t nodeIndex) const;

    /** @brief Get the number of connections for a given node index.
     * @param nodeIndex The index of the node whose connections to count.
     * @return The number of connections for the specified node.
     */
    size_t getNumConnections(size_t nodeIndex) const;

    /** @brief Get a pointer to an edge between two nodes specified by their indices.
     * @param sourceIndex The index of the source node.
     * @param targetIndex The index of the target node.
     * @return A pointer to the edge if it exists, nullptr otherwise.
     */
    const Edge *getEdge(size_t sourceIndex, size_t targetIndex) const;

    /** @brief Get the index of a node by its ID.
     * @param node_id The ID of the node to find    .
     * @return The index of the node if it exists, or a special value (e.g., -1) if it does not exist.
     */
    std::optional<size_t> getNodeIndexByID(const std::string &node_id) const;

  private:
    std::vector<Node> m_nodes;                           // Vector to store nodes in the graph
    std::unordered_map<std::string, size_t> m_nodeIdMap; // Map of node_id string to size_t for quick lookups
    mutable std::shared_mutex
        m_mutex; // Mutex for thread-safe access to the graph data structures with Write/Read locks

    /** @brief Get the index of a node or create it if it doesn't exist.
     * @param node_id The ID of the node.
     * @return The index of the node.
     */
    size_t getOrCreateNodeIndex(const std::string &node_id);

    static double calculateEdgeWeight(ConnectionType connectionType, const std::vector<ConnectionCondition> &conditions,
                                      double baseWeight);
    static double calculateEdgeCapacity(ConnectionType connectionType,
                                        const std::vector<ConnectionCondition> &conditions, double baseWeight);
};

#endif // GRAPH_HPP
