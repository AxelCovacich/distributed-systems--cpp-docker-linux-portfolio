#include "graphLoader.hpp"
#include "unity.h"

void testLoadFromRawString() {
    std::shared_ptr<Graph> graph = std::make_shared<Graph>();
    GraphLoader loader(graph);

    std::string validJson = R"({
    "nodes": [
        {
        "node_id": "N001",
        "node_name": "East Fulfillment Center",
        "node_type": "fulfillment_center",
        "node_description": "Main food and medicine center",
        "node_location":{
            "latitude": 40.7128,
            "longitude": -74.0060
        },
        "node_tags": ["food", "ammo"],
        "is_secure": true,
        "is_active": true,
        "connections": [
        {
            "to": "N002",
            "connection_type": "road",
            "connection_conditions": ["infected_activity"],
            "base_weight": 20
        }
        ],
        "schema": {
        "version": 1.0
        }
        }
    ]
    })";

    LoadResult result = loader.loadFromRawString(validJson);
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Graph loaded successfully", result.message.c_str());
}

void testLoadFromRawStringDuplicateNodeID() {
    std::shared_ptr<Graph> graph = std::make_shared<Graph>();
    GraphLoader loader(graph);

    std::string duplicateNodeJson = R"({
    "nodes": [
        {
        "node_id": "N001",
        "node_name": "East Fulfillment Center",
        "node_type": "fulfillment_center",
        "node_description": "Main food and medicine center",
        "node_location":{
            "latitude": 40.7128,
            "longitude": -74.0060
        },
        "node_tags": ["food", "ammo"],
        "is_secure": true,
        "is_active": true,
        "connections": [
        {
            "to": "N002",
            "connection_type": "road",
            "connection_conditions": ["infected_activity"],
            "base_weight": 20
        }
        ],
        "schema": {
        "version": 1.0
        }
        },
        {
        "node_id": "N001",
        "node_name": "Duplicate Node",
        "node_type": "market",
        "node_description": "This node has a duplicate ID",
        "node_location":{
            "latitude": 34.0522,
            "longitude": -118.2437
        },
        "node_tags": ["water"],
        "is_secure": false,
        "is_active": false,
        "connections": [
        {
            "to": "N002",
            "connection_type": "road",
            "connection_conditions": ["infected_activity"],
            "base_weight": 20
        }
        ],
        "schema": {
        "version": 1.0
        }

        }
    ]
    })";

    LoadResult result = loader.loadFromRawString(duplicateNodeJson);
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Failed to load graph: Duplicate node ID found: N001", result.errorMessage.c_str());
}

void testLoadFromRawStringSelfLoopFails() {
    std::shared_ptr<Graph> graph = std::make_shared<Graph>();
    GraphLoader loader(graph);

    std::string selfLoopJson = R"({
    "nodes": [
        {
        "node_id": "N001",
        "node_name": "Self Loop Node",
        "node_type": "market",
        "node_description": "This node has a self-loop connection",
        "node_location":{
            "latitude": 34.0522,
            "longitude": -118.2437
        },
        "node_tags": ["water"],
        "is_secure": false,
        "is_active": false,
        "connections": [
        {
            "to": "N001",
            "connection_type": "road",
            "connection_conditions": ["infected_activity"],
            "base_weight": 20
        }
        ],
        "schema": {
        "version": 1.0
        }

        }
    ]
    })";

    LoadResult result = loader.loadFromRawString(selfLoopJson);
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Failed to load graph: Node cannot have a connection to itself: N001",
                             result.errorMessage.c_str());
}

void testLoadFromRawStringMultipleNodes() {
    std::shared_ptr<Graph> graph = std::make_shared<Graph>();
    GraphLoader loader(graph);

    std::string validJson = R"({
    "nodes": [
        {
        "node_id": "N001",
        "node_name": "East Fulfillment Center",
        "node_type": "fulfillment_center",
        "node_description": "Main food and medicine center",
        "node_location":{
            "latitude": 40.7128,
            "longitude": -74.0060
        },
        "node_tags": ["food", "ammo"],
        "is_secure": true,
        "is_active": true,
        "connections": [
        {
            "to": "N002",
            "connection_type": "road",
            "connection_conditions": ["infected_activity"],
            "base_weight": 20
        }
        ],
        "schema": {
        "version": 1.0
        }
        },
        {
        "node_id": "N002",
        "node_name": "West Market",
        "node_type": "market",
        "node_description": "A market on the west side",
        "node_location":{
            "latitude": 34.0522,
            "longitude": -118.2437
        },
        "node_tags": ["water"],
        "is_secure": false,
        "is_active": false,
        "connections": [
        {
            "to": "N003",
            "connection_type": "road",
            "connection_conditions": ["infected_activity"],
            "base_weight": 20
        }
        ],
        "schema": {
        "version": 1.0
        }

        }
    ]
    })";

    LoadResult result = loader.loadFromRawString(validJson);
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Graph loaded successfully", result.message.c_str());

    // check placeholder Node N003 was created by the connection from N002
    TEST_ASSERT_TRUE(graph->nodeExists("N003"));
    Node const *nodeN003 = graph->getNodeByID("N003");
    TEST_ASSERT_NOT_NULL(nodeN003);
    TEST_ASSERT_EQUAL_STRING("N003", nodeN003->node_id.c_str());
    TEST_ASSERT_FALSE(nodeN003->is_initialized); // Placeholder node should not be initialized
}