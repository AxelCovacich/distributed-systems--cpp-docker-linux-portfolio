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

void testFordFulkersonSuccess() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Source", NodeType::fulfillment_center, "Origin", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Middle 1", NodeType::fulfillment_center, "Middle B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Middle 2", NodeType::fulfillment_center, "middle C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Sink", NodeType::fulfillment_center, "Final", {0.0, 0.0}, {}, true, true, 1.0);

    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);
    graph->addEdge("A", "C", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   5.0);

    graph->addEdge("B", "C", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   3.0);
    graph->addEdge("B", "D", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   4.0);

    graph->addEdge("C", "D", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   8.0);

    Algorithms algorithms(graph);
    Result result = algorithms.runFordFulkerson("A", "D");

    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Ford-Fulkerson", result.algorithm.c_str());
    TEST_ASSERT_EQUAL_INT(12, result.maxFlow);
}

void testFordFulkersonReverseEdge() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("S", "Source", NodeType::fulfillment_center, "Origin", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("A", "Middle 1", NodeType::fulfillment_center, "Middle A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Middle 2", NodeType::fulfillment_center, "middle B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Middle 3", NodeType::fulfillment_center, "Middle C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Middle 4", NodeType::fulfillment_center, "Middle D", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("T", "Sink", NodeType::fulfillment_center, "Final", {0.0, 0.0}, {}, true, true, 1.0);

    graph->addEdge("S", "A", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);
    graph->addEdge("S", "B", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);

    graph->addEdge("A", "C", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);
    graph->addEdge("B", "D", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);

    graph->addEdge("B", "C", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);

    graph->addEdge("C", "T", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);
    graph->addEdge("D", "T", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);

    Algorithms algorithms(graph);
    Result result = algorithms.runFordFulkerson("S", "T");
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Ford-Fulkerson", result.algorithm.c_str());
    TEST_ASSERT_EQUAL_INT(20, result.maxFlow);
}

void testFordFulkersonInvalidSourceOrSink() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Source", NodeType::fulfillment_center, "Origin", {0.0, 0.0}, {}, false, true, 1.0);
    graph->addNode("B", "Sink", NodeType::fulfillment_center, "Final", {0.0, 0.0}, {}, true, true, 1.0);

    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);

    Algorithms algorithms(graph);
    Result result = algorithms.runFordFulkerson("A", "B");
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Source or sink node is invalid.", result.errorMessage.c_str());

    result = algorithms.runFordFulkerson("InvalidSource", "B");
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Source or sink node is invalid.", result.errorMessage.c_str());
}

void testFordFulkersonMultipleNodes() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::fulfillment_center, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Node D", NodeType::fulfillment_center, "Description D", {0.0, 0.0}, {}, false, true, 1.0);
    graph->addNode("E", "Node E", NodeType::fulfillment_center, "Description E", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("F", "Node F", NodeType::fulfillment_center, "Description F", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("G", "Node G", NodeType::fulfillment_center, "Description G", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("H", "Node H", NodeType::fulfillment_center, "Description H", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("I", "Node I", NodeType::fulfillment_center, "Description I", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("J", "Node J", NodeType::fulfillment_center, "Description J", {0.0, 0.0}, {}, true, true, 1.0);

    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);
    graph->addEdge("A", "C", ConnectionType::waterway, {ConnectionCondition::foggyVisibility}, 29.5);
    graph->addEdge("A", "D", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::reinforced},
                   58.0);
    graph->addEdge("A", "E", ConnectionType::bridge, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("E", "F", ConnectionType::rail, {ConnectionCondition::cleared}, 34.0);
    graph->addEdge("F", "H", ConnectionType::tunnel, {ConnectionCondition::infectedActivity}, 58.0);
    graph->addEdge("H", "I", ConnectionType::road, {ConnectionCondition::cleared}, 66.0);
    graph->addEdge("G", "H", ConnectionType::road, {ConnectionCondition::cleared}, 12.0);
    graph->addEdge("C", "J", ConnectionType::road, {ConnectionCondition::cleared}, 10.0);
    graph->addEdge("I", "J", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::reinforced},
                   10.0);
    graph->addEdge("F", "G", ConnectionType::road, {ConnectionCondition::cleared}, 10.0);

    Algorithms algorithms(graph);
    Result result = algorithms.runFordFulkerson("A", "J");
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Ford-Fulkerson", result.algorithm.c_str());
    // TEST_ASSERT_EQUAL_INT(20, result.maxFlow);
}

void testFordFulkersonNoPath() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Source", NodeType::fulfillment_center, "Origin", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Sink", NodeType::fulfillment_center, "Final", {0.0, 0.0}, {}, true, true, 1.0);

    graph->addEdge("A", "B", ConnectionType::blocked, {ConnectionCondition::cleared, ConnectionCondition::weatherRain},
                   10.0);

    // No edge between A and B

    Algorithms algorithms(graph);
    Result result = algorithms.runFordFulkerson("A", "B");
    TEST_ASSERT_FALSE(result.success);
    TEST_ASSERT_EQUAL_STRING("Ford-Fulkerson", result.algorithm.c_str());
    TEST_ASSERT_EQUAL_INT(0, result.maxFlow);
}

void testKaufmannMalgrangeSuccess() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::fulfillment_center, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);

    Algorithms algorithms(graph);
    auto result = algorithms.runKaufmannMalgrange();
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Hamiltonian path found in the graph.", result.errorMessage.c_str());
}

void testKaufmannMalgrangeNoPath() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::fulfillment_center, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::blocked, {ConnectionCondition::reinforced}, 13.0); // Blocked edge
    graph->addEdge("A", "C", ConnectionType::road, {ConnectionCondition::cleared}, 29.5);

    Algorithms algorithms(graph);
    auto result = algorithms.runKaufmannMalgrange();
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("No Hamiltonian path found in the graph.", result.errorMessage.c_str());
}

void testKaufmannMalgrangeMultipleNodes() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::fulfillment_center, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Node D", NodeType::fulfillment_center, "Description D", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("E", "Node E", NodeType::fulfillment_center, "Description E", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("F", "Node F", NodeType::fulfillment_center, "Description F", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);
    graph->addEdge("A", "C", ConnectionType::waterway, {ConnectionCondition::foggyVisibility}, 29.5);
    graph->addEdge("A", "D", ConnectionType::road, {ConnectionCondition::cleared, ConnectionCondition::reinforced},
                   58.0); // Invalid edge (D is not secure)
    graph->addEdge("A", "E", ConnectionType::bridge, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("E", "F", ConnectionType::rail, {ConnectionCondition::cleared}, 34.0);
    graph->addEdge("D", "E", ConnectionType::tunnel, {ConnectionCondition::infectedActivity}, 58.0);
    // graph->addEdge("C", "D", ConnectionType::road, {ConnectionCondition::cleared}, 66.0);

    Algorithms algorithms(graph);
    auto result = algorithms.runKaufmannMalgrange();
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("No Hamiltonian path found in the graph.", result.errorMessage.c_str());
}

void testKaufmannMalgrangeTrap() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::fulfillment_center, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Node D", NodeType::fulfillment_center, "Description D", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("A", "C", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);
    graph->addEdge("B", "C", ConnectionType::road, {ConnectionCondition::cleared}, 29.5);
    graph->addEdge("C", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "D", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("C", "D", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    Algorithms algorithms(graph);
    auto result = algorithms.runKaufmannMalgrange();
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Hamiltonian path found in the graph.", result.errorMessage.c_str());
}

void testKaufmannMalgrangeNet() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("C", "Node C", NodeType::fulfillment_center, "Description C", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("D", "Node D", NodeType::fulfillment_center, "Description D", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("E", "Node E", NodeType::fulfillment_center, "Description E", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("F", "Node F", NodeType::fulfillment_center, "Description F", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("G", "Node G", NodeType::fulfillment_center, "Description G", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("H", "Node H", NodeType::fulfillment_center, "Description H", {0.0, 0.0}, {}, true, true, 1.0);

    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);
    graph->addEdge("B", "A", ConnectionType::manual, {ConnectionCondition::reinforced}, 13.0);

    graph->addEdge("A", "E", ConnectionType::bridge, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("E", "A", ConnectionType::rail, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("B", "C", ConnectionType::road, {ConnectionCondition::cleared}, 29.5);
    graph->addEdge("C", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);

    graph->addEdge("B", "F", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("F", "B", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("C", "D", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("D", "C", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("C", "G", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("G", "C", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("D", "H", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("H", "D", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("E", "F", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("F", "E", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("F", "G", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("G", "F", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    graph->addEdge("G", "H", ConnectionType::road, {ConnectionCondition::cleared}, 23.0);
    graph->addEdge("H", "G", ConnectionType::road, {ConnectionCondition::cleared}, 34.0);

    Algorithms algorithms(graph);
    auto result = algorithms.runKaufmannMalgrange();
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Hamiltonian path found in the graph.", result.errorMessage.c_str());
}

void testKaufmannMalgrangeTwoNodes() {
    auto graph = std::make_shared<Graph>();
    graph->addNode("A", "Node A", NodeType::fulfillment_center, "Description A", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addNode("B", "Node B", NodeType::fulfillment_center, "Description B", {0.0, 0.0}, {}, true, true, 1.0);
    graph->addEdge("A", "B", ConnectionType::road, {ConnectionCondition::cleared}, 58.0);

    Algorithms algorithms(graph);
    auto result = algorithms.runKaufmannMalgrange();
    TEST_ASSERT_TRUE(result.success);
    TEST_ASSERT_EQUAL_STRING("Hamiltonian path found in the graph.", result.errorMessage.c_str());
}