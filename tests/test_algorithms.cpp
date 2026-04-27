#include "algorithms.hpp"
#include "graph.hpp"
#include "unity.h"

void testBellmanFordSuccess() {
    // Create a simple graph for testing
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::market, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::market, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::market, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);
    graph->addEdge("A", "C", ConnectionType::waterway, {ConnectionCondition::foggyVisibility}, 29.5);

    Algorithms algorithms(graph);
    Result result = algorithms.runBellmanFord("A");

    TEST_ASSERT_EQUAL_INT(3, graph->getNumberOfNodes());

    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Bellman-Ford", result.algorithm.c_str());
    TEST_ASSERT_EQUAL_STRING("", result.errorMessage.c_str());
    TEST_ASSERT_DOUBLE_WITHIN(100.0, 100.0, result.executionTime); // Check if execution time is recorded
    TEST_ASSERT_EQUAL(3, result.numberOfNodes);                    // Check if number of nodes is correct
    TEST_ASSERT_EQUAL(3, result.numberOfEdges);                    // Check if number of edges is correct
}

void testBellmanFordInvalidSource() {
    // Create a simple graph for testing
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::market, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::market, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);

    Algorithms algorithms(graph);

    Result result = algorithms.runBellmanFord("InvalidNode");
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Source node is invalid.", result.errorMessage.c_str());
}

void testBellmanFordNotEnoughNodes() {
    // Create a simple graph with only one market node and one fulfillment center
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::market, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);

    Algorithms algorithms(graph);

    Result result = algorithms.runBellmanFord("A");
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("There must be at least two valid market nodes in the graph.",
                             result.errorMessage.c_str());
}

void testBellmanFordNoValidEdges() {
    // Create a simple graph with valid market nodes but no valid edges
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::market, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::market, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::blocked, {ConnectionCondition::cleared}, 58.0); // Blocked edge

    Algorithms algorithms(graph);

    Result result = algorithms.runBellmanFord("A");
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("No valid edges found in the graph.", result.errorMessage.c_str());
}

void testBellmanFordMultipleNodes() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::market, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::market, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::market, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Node D", NodeType::market, "Description D", {0.0, 0.0}, {}, false, true, 1.0);
    graph->addNode("E", "Node E", NodeType::market, "Description E", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("F", "Node F", NodeType::market, "Description F", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("G", "Node G", NodeType::fulfillment_center, "Description G", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("H", "Node H", NodeType::market, "Description H", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("I", "Node I", NodeType::market, "Description I", {0.0, 0.0}, {}, true, false, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);
    graph->addEdge("A", "C", ConnectionType::waterway, {ConnectionCondition::foggyVisibility}, 29.5);
    graph->addEdge("A", "D", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::reinforced},
                   58.0); // Invalid edge (D is not secure)
    graph->addEdge("A", "E", ConnectionType::bridge, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("E", "F", ConnectionType::rail, {ConnectionCondition::cleared}, 34.0);
    graph->addEdge("F", "H", ConnectionType::tunnel, {ConnectionCondition::infectedActivity}, 58.0);
    graph->addEdge("H", "I", ConnectionType::road, {ConnectionCondition::cleared},
                   66.0); // Invalid edge (I is not active)
    graph->addEdge("G", "H", ConnectionType::road, {ConnectionCondition::cleared},
                   12.0); // Invalid edge (G is a fulfillment center)

    Algorithms algorithms(graph);
    Result result = algorithms.runBellmanFord("A");

    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Bellman-Ford", result.algorithm.c_str());
    TEST_ASSERT_EQUAL_STRING("", result.errorMessage.c_str());
    TEST_ASSERT_DOUBLE_WITHIN(100.0, 100.0, result.executionTime); // Check if execution time is recorded
    TEST_ASSERT_EQUAL(6, result.numberOfNodes);                    // Check if number of nodes is correct
    TEST_ASSERT_EQUAL(6,
                      result.numberOfEdges); // Check if number of edges is correct (only valid edges should be counted)
}

void testBellmanFordNegativeCycle() {
    // Create a graph with a negative cycle for testing
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::market, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::market, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::market, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 2.0);
    graph->addEdge("C", "A", ConnectionType::waterway, {ConnectionCondition::foggyVisibility}, -29.5);

    Algorithms algorithms(graph);
    Result result = algorithms.runBellmanFord("A");

    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Bellman-Ford", result.algorithm.c_str());
    TEST_ASSERT_EQUAL_STRING("Negative weight cycle detected.", result.errorMessage.c_str());
}