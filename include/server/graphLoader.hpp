#ifndef GRAPHLOADER_HPP
#define GRAPHLOADER_HPP

#include "graph.hpp"
#include "nlohmann/json.hpp"
#include <string>
#include <unordered_set>

using json = nlohmann::json;

struct LoadResult {
    bool success;
    std::string message;
    std::string errorMessage;
};

class GraphLoader {
  public:
    /** @brief Constructs a GraphLoader with the given Graph reference.
     * @param graph A shared pointer to the Graph instance that will be populated with the loaded data.
     */
    GraphLoader(std::shared_ptr<Graph> graph);

    /** @brief Loads a graph from a raw JSON string.
     * @param rawString The JSON string containing the graph data.
     * @return A LoadResult indicating the success or failure of the operation.
     */
    LoadResult loadFromRawString(const std::string &rawString);

  private:
    std::shared_ptr<Graph> m_graph; // Shared pointer to the graph instance that will be populated with the loaded data

    /** @brief Converts a string representation of a node type to its corresponding enum value.
     * @param typeStr The string representation of the node type (e.g., "fulfillment_center", "market").
     * @return The corresponding NodeType enum value.
     * @throws std::runtime_error if the input string does not match any known node type.
     */
    static NodeType stringToNodeType(const std::string &typeStr);

    /** @brief Converts a string representation of a connection type to its corresponding enum value.
     * @param typeStr The string representation of the connection type (e.g., "road", "rail", "trail").
     * @return The corresponding ConnectionType enum value.
     * @throws std::runtime_error if the input string does not match any known connection type.
     */
    static ConnectionType stringToConnectionType(const std::string &typeStr);

    /** @brief Converts a string representation of a connection condition to its corresponding enum value.
     * @param conditionStr The string representation of the connection condition (e.g., "infectedActivity",
     * "watherRain").
     * @return The corresponding ConnectionCondition enum value.
     * @throws std::runtime_error if the input string does not match any known connection condition.
     */
    static ConnectionCondition stringToConnectionCondition(const std::string &conditionStr);
};

#endif // GRAPHLOADER_HPP