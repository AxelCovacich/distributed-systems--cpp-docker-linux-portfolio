#include "graphLoader.hpp"

GraphLoader::GraphLoader(std::shared_ptr<Graph> graph)
    : m_graph(std::move(graph)) {
}

LoadResult GraphLoader::loadFromRawString(const std::string &rawString) {
    LoadResult result;
    try {
        auto jsonData = json::parse(rawString);

        if (!jsonData.contains("nodes")) {
            throw std::runtime_error("JSON must contain 'nodes' field");
        }

        std::unordered_set<std::string> nodeIds; // To track unique node IDs

        // check if json contains necessary fields
        for (const auto &nodeJson : jsonData["nodes"]) {
            if (!nodeJson.contains("node_id") || !nodeJson.contains("node_type") || !nodeJson.contains("is_secure") ||
                !nodeJson.contains("is_active") || !nodeJson.contains("connections")) {

                throw std::runtime_error("Each node must contain all mandatory fields: 'node_id', 'node_type', "
                                         "'is_secure', 'is_active', 'connections'");
            }

            if (!nodeJson.at("connections").is_array()) {
                throw std::runtime_error("'connections' field must be an array");
            }

            for (const auto &connection : nodeJson.at("connections")) {
                if (!connection.contains("to") || !connection.contains("connection_type") ||
                    !connection.contains("connection_conditions") || !connection.contains("base_weight")) {
                    throw std::runtime_error("Each connection must contain all mandatory fields: 'to', "
                                             "'connection_type', 'connection_conditions', 'base_weight'");
                }
                if (connection.at("to").get<std::string>() == nodeJson.at("node_id").get<std::string>()) {
                    throw std::runtime_error("Node cannot have a connection to itself: " +
                                             nodeJson.at("node_id").get<std::string>());
                }
            }

            std::string NodeId = nodeJson.at("node_id").get<std::string>();
            if (nodeIds.find(NodeId) != nodeIds.end()) {
                throw std::runtime_error("Duplicate node ID found: " + NodeId);
            }
            nodeIds.insert(NodeId);

            std::vector<std::string> tags;
            for (const auto &nodeTags : nodeJson.at("node_tags")) {
                tags.push_back(nodeTags.get<std::string>());
            }

            NodeLocation location{nodeJson.at("node_location").at("latitude").get<double>(),
                                  nodeJson.at("node_location").at("longitude").get<double>()};

            m_graph->addNode(nodeJson.at("node_id").get<std::string>(), nodeJson.at("node_name").get<std::string>(),
                             stringToNodeType(nodeJson.at("node_type").get<std::string>()),
                             nodeJson.at("node_description").get<std::string>(), location, tags,
                             nodeJson.at("is_secure").get<bool>(), nodeJson.at("is_active").get<bool>(),
                             nodeJson.at("schema").at("version").get<double>());

            // Add edges for the current node
            // If node is sink, it won't have connections, so it will not enter this loop (json must be [])
            for (const auto &connection : nodeJson.at("connections")) {

                std::vector<ConnectionCondition> connectionConditions;
                for (const auto &condition : connection.at("connection_conditions")) {
                    connectionConditions.push_back(stringToConnectionCondition(condition.get<std::string>()));
                }
                m_graph->addEdge(nodeJson.at("node_id").get<std::string>(), connection.at("to").get<std::string>(),
                                 stringToConnectionType(connection.at("connection_type").get<std::string>()),
                                 connectionConditions, connection.at("base_weight").get<double>());
                connectionConditions.clear(); // Clean up conditions for next edge
            }

            // clean up collections for next iteration
            tags.clear();
        }

        // graph.loadFromJson(jsonData);
        result.success = true;
        result.message = "Graph loaded successfully";
    } catch (const json::parse_error &e) {
        result.success = false;
        result.errorMessage = std::string("JSON Syntax Error: ") + e.what();
    } catch (const std::exception &e) {
        result.success = false;
        result.errorMessage = std::string("Failed to load graph: ") + e.what();
    }
    return result;
}

NodeType GraphLoader::stringToNodeType(const std::string &typeStr) {
    if (typeStr == "fulfillment_center")
        return NodeType::fulfillment_center;
    if (typeStr == "market")
        return NodeType::market;

    throw std::runtime_error("Unknown node type: " + typeStr);
}

ConnectionType GraphLoader::stringToConnectionType(const std::string &typeStr) {
    if (typeStr == "road")
        return ConnectionType::road;
    if (typeStr == "rail")
        return ConnectionType::rail;
    if (typeStr == "trail")
        return ConnectionType::trail;
    if (typeStr == "tunnel")
        return ConnectionType::tunnel;
    if (typeStr == "bridge")
        return ConnectionType::bridge;
    if (typeStr == "waterway")
        return ConnectionType::waterway;
    if (typeStr == "drone")
        return ConnectionType::drone;
    if (typeStr == "blocked")
        return ConnectionType::blocked;
    if (typeStr == "manual")
        return ConnectionType::manual;

    throw std::runtime_error("Unknown connection type: " + typeStr);
}

ConnectionCondition GraphLoader::stringToConnectionCondition(const std::string &conditionStr) {
    if (conditionStr == "infected_activity")
        return ConnectionCondition::infectedActivity;
    if (conditionStr == "weather_rain")
        return ConnectionCondition::weatherRain;
    if (conditionStr == "foggy_visibility")
        return ConnectionCondition::foggyVisibility;
    if (conditionStr == "cleared")
        return ConnectionCondition::cleared;
    if (conditionStr == "reinforced")
        return ConnectionCondition::reinforced;

    throw std::runtime_error("Unknown connection condition: " + conditionStr);
}