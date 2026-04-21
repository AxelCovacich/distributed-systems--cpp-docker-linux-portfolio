#define UNITY_INCLUDE_DOUBLE
#include "graph.hpp"
#include "unity.h"

void testGetEdgeTypeModifiers() {
    TEST_ASSERT_EQUAL_DOUBLE(1.0, Graph::getModifierForType(ConnectionType::road));
    TEST_ASSERT_EQUAL_DOUBLE(0.7, Graph::getModifierForType(ConnectionType::rail));
    TEST_ASSERT_EQUAL_DOUBLE(1.3, Graph::getModifierForType(ConnectionType::trail));
    TEST_ASSERT_EQUAL_DOUBLE(1.1, Graph::getModifierForType(ConnectionType::tunnel));
    TEST_ASSERT_EQUAL_DOUBLE(1.4, Graph::getModifierForType(ConnectionType::bridge));
    TEST_ASSERT_EQUAL_DOUBLE(0.9, Graph::getModifierForType(ConnectionType::waterway));
    TEST_ASSERT_EQUAL_DOUBLE(1.2, Graph::getModifierForType(ConnectionType::drone));
    TEST_ASSERT_TRUE(std::isinf(Graph::getModifierForType(ConnectionType::blocked)));
    TEST_ASSERT_EQUAL_DOUBLE(1.6, Graph::getModifierForType(ConnectionType::manual));
}

void testGetEdgeConditionsModifiers() {

    TEST_ASSERT_EQUAL_DOUBLE(0.3, Graph::getModifierForCondition(ConnectionCondition::infectedActivity));
    TEST_ASSERT_EQUAL_DOUBLE(0.2, Graph::getModifierForCondition(ConnectionCondition::weatherRain));
    TEST_ASSERT_EQUAL_DOUBLE(0.1, Graph::getModifierForCondition(ConnectionCondition::foggyVisibility));
    TEST_ASSERT_EQUAL_DOUBLE(-0.2, Graph::getModifierForCondition(ConnectionCondition::cleared));
    TEST_ASSERT_EQUAL_DOUBLE(-0.3, Graph::getModifierForCondition(ConnectionCondition::reinforced));
}

void testAddNode() {
    Graph graph;
    graph.addNode("N001", "Fullfillment Center 1", NodeType::fulfillment_center, "Description of Node 1",
                  {40.7128, -74.0060}, {"food", "ammo"}, true, true, 1.0);
    graph.addNode("N002", "Market 1", NodeType::market, "Description of Node 2", {34.0522, -118.2437}, {"ammo"}, false,
                  true, 1.0);
    // Add more assertions to verify the nodes were added correctly

    size_t numNodes = graph.getNumberOfNodes();
    TEST_ASSERT_EQUAL(2, numNodes);
    TEST_ASSERT_TRUE(graph.nodeExists("N001"));
    TEST_ASSERT_TRUE(graph.nodeExists("N002"));

    const Node *node1 = graph.getNodeByID("N001");
    TEST_ASSERT_NOT_NULL(node1);
    TEST_ASSERT_EQUAL_STRING("Fullfillment Center 1", node1->node_name.c_str());
    TEST_ASSERT_EQUAL(NodeType::fulfillment_center, node1->node_type);
    TEST_ASSERT_EQUAL_STRING("Description of Node 1", node1->node_description.c_str());
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 40.7128, node1->location.latitude);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, -74.0060, node1->location.longitude);
    TEST_ASSERT_EQUAL(2, node1->node_tags.size());
    TEST_ASSERT_EQUAL_STRING("food", node1->node_tags[0].c_str());
    TEST_ASSERT_EQUAL_STRING("ammo", node1->node_tags[1].c_str());
    TEST_ASSERT_TRUE(node1->is_secure);
    TEST_ASSERT_TRUE(node1->is_active);
    TEST_ASSERT_EQUAL_DOUBLE(1.0, node1->version);

    const Node *node2 = graph.getNodeByIndex(1);
    TEST_ASSERT_NOT_NULL(node2);
    TEST_ASSERT_EQUAL_STRING("Market 1", node2->node_name.c_str());
    TEST_ASSERT_EQUAL(NodeType::market, node2->node_type);
    TEST_ASSERT_EQUAL_STRING("Description of Node 2", node2->node_description.c_str());
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 34.0522, node2->location.latitude);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, -118.2437, node2->location.longitude);
    TEST_ASSERT_EQUAL(1, node2->node_tags.size());
    TEST_ASSERT_EQUAL_STRING("ammo", node2->node_tags[0].c_str());
    TEST_ASSERT_FALSE(node2->is_secure);
    TEST_ASSERT_TRUE(node2->is_active);
    TEST_ASSERT_EQUAL_DOUBLE(1.0, node2->version);
}

void testAddEdge() {
    Graph graph;
    graph.addNode("N001", "Fullfillment Center 1", NodeType::fulfillment_center, "Description of Node 1",
                  {40.7128, -74.0060}, {"food", "ammo"}, true, true, 1.0);
    graph.addNode("N002", "Market 1", NodeType::market, "Description of Node 2", {34.0522, -118.2437}, {"ammo"}, false,
                  true, 1.0);

    graph.addEdge("N001", "N002", ConnectionType::road, {ConnectionCondition::cleared}, 10.0);

    graph.addEdge("N001", "N003", ConnectionType::rail, {ConnectionCondition::weatherRain},
                  20.0); // Adding an edge to a non-existent node should create a placeholder node

    const Node *node1 = graph.getNodeByID("N001");
    TEST_ASSERT_NOT_NULL(node1);
    TEST_ASSERT_EQUAL(2, node1->connections.size());

    const Edge *edge = graph.getEdge(0, 1);
    TEST_ASSERT_NOT_NULL(edge);
    TEST_ASSERT_EQUAL(1, edge->connection_conditions.size());
    TEST_ASSERT_EQUAL(ConnectionType::road, edge->connection_type);
    TEST_ASSERT_EQUAL(ConnectionCondition::cleared, edge->connection_conditions[0]);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 10.0, edge->base_weight);

    const Node *node3 = graph.getNodeByID("N003");
    TEST_ASSERT_NOT_NULL(node3);
    TEST_ASSERT_TRUE(node3->node_id == "N003");
    TEST_ASSERT_FALSE(node3->is_initialized);        // The placeholder node should not be initialized
    TEST_ASSERT_EQUAL(0, node3->connections.size()); // The placeholder node should not have any connections

    size_t numEdges = graph.getConnections(0).size();
    TEST_ASSERT_EQUAL(2, numEdges);
    size_t numEdges2 = graph.getConnections(1).size();
    TEST_ASSERT_EQUAL(0, numEdges2);

    const Edge *edge2 = graph.getEdge(0, 2);
    TEST_ASSERT_NOT_NULL(edge2);
    TEST_ASSERT_EQUAL(ConnectionType::rail, edge2->connection_type);
    TEST_ASSERT_EQUAL(ConnectionCondition::weatherRain, edge2->connection_conditions[0]);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 20.0, edge2->base_weight);
}

void testAddEdgeWithNonExistentNodes() {
    Graph graph;
    graph.addEdge("N001", "N002", ConnectionType::road, {ConnectionCondition::cleared}, 10.0);

    TEST_ASSERT_TRUE(graph.nodeExists("N001"));
    TEST_ASSERT_TRUE(graph.nodeExists("N002"));

    const Node *node1 = graph.getNodeByID("N001");
    TEST_ASSERT_NOT_NULL(node1);
    TEST_ASSERT_TRUE(node1->node_id == "N001");
    TEST_ASSERT_FALSE(node1->is_initialized);        // The placeholder node should not be initialized
    TEST_ASSERT_EQUAL(1, node1->connections.size()); // The edge should be added to the placeholder node

    const Node *node2 = graph.getNodeByID("N002");
    TEST_ASSERT_NOT_NULL(node2);
    TEST_ASSERT_TRUE(node2->node_id == "N002");
    TEST_ASSERT_FALSE(node2->is_initialized);        // The placeholder node should not be initialized
    TEST_ASSERT_EQUAL(0, node2->connections.size()); // The target node should not have any connections

    const Edge *edge = graph.getEdge(0, 1);
    TEST_ASSERT_NOT_NULL(edge);
    TEST_ASSERT_EQUAL(ConnectionType::road, edge->connection_type);
    TEST_ASSERT_EQUAL(ConnectionCondition::cleared, edge->connection_conditions[0]);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 10.0, edge->base_weight);
}