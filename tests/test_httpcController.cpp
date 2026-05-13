#include "MockRepository.hpp"
#include "algorithms.hpp"
#include "graph.hpp"
#include "graphLoader.hpp"
#include "httpController.hpp"
#include "unity.h"
#include <httplib.h>
#include <nlohmann/json.hpp>

void testPostMap() {

    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;

    req.body = R"({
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
    httplib::Response res;
    httpController.handlePostMap(req, res);
    TEST_ASSERT_EQUAL(201, res.status);
    TEST_ASSERT_EQUAL_STRING("Graph loaded successfully", res.body.c_str());
}

void testPostMapFails() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;

    req.body = R"({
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
       
        "schema": {
        "version": 1.0
        }
        }
    ]
    })";
    httplib::Response res;
    httpController.handlePostMap(req, res);
    TEST_ASSERT_EQUAL(400, res.status);
    TEST_ASSERT_TRUE(
        res.body.find("Failed to load graph: Each node must contain all mandatory fields: 'node_id', 'node_type', "
                      "'is_secure', 'is_active', 'connections'") != std::string::npos);
}

void testGetResults() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    // Simulate saving a result in the mock repository
    nlohmann::json dummy_result = {
        {"algorithm", "Bellman-Ford"}, {"status", "success"}, {"data", {1, 2, 3, 4, 5}}, {"timestamp", 1713216000}};
    mockRepo->saveResult(dummy_result);

    // Call the handler to get results
    httpController.handleGetResults(req, res);

    TEST_ASSERT_EQUAL(200, res.status);
    nlohmann::json response_json = nlohmann::json::parse(res.body);
    TEST_ASSERT_TRUE(response_json.is_array());
}

void testCallBellmanFord() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    req.method = "POST";
    req.path = "/request/markets-path";
    req.body = R"({"source_node":"A"})";
    req.set_header("Content-Type", "application/json");

    // Call Bellman-Ford algorithm
    httpController.handleRunBellmanFord(req, res);
    string response_body = res.body;
    TEST_ASSERT_EQUAL(422, res.status);
    TEST_ASSERT_EQUAL_STRING("Error executing algorithm: Source node is invalid.", response_body.c_str());
    // Verify that the result wasn't saved in the mock repository
    TEST_ASSERT_EQUAL(0, mockRepo->mock_db.size());
}

void testCallBellmanFordNoSourceNode() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    // Call Bellman-Ford algorithm with missing source_node
    req.method = "POST";
    req.path = "/request/markets-path";
    req.body = R"({"something":"not_source_node"})";
    req.set_header("Content-Type", "application/json");

    httpController.handleRunBellmanFord(req, res);

    string response_body = res.body;
    TEST_ASSERT_EQUAL(400, res.status);
    TEST_ASSERT_EQUAL_STRING(
        "Error processing request: Invalid request body: 'source_node' field is missing or not a string",
        response_body.c_str());

    // Verify that no result was saved in the mock repository
    TEST_ASSERT_EQUAL(0, mockRepo->mock_db.size());
}

void testCallFordFulkersonNoSourceOrSinkNode() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    // Call Ford-Fulkerson algorithm with missing source_node and sink_node
    req.method = "POST";
    req.path = "/request/fulfillment-flow";
    req.set_header("Content-Type", "application/json");
    req.body = R"({"not_source_or_sink": "value"})";

    httpController.handleRunFordFulkerson(req, res);

    string response_body = res.body;
    TEST_ASSERT_EQUAL_STRING("Error processing request: Invalid request body: 'source_node' and/or 'sink_node' fields "
                             "are missing or not strings",
                             response_body.c_str());
    TEST_ASSERT_EQUAL(400, res.status);
    // Verify that no result was saved in the mock repository
    TEST_ASSERT_EQUAL(0, mockRepo->mock_db.size());
}

void testCallFordFulkersonEqualSourceSink() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    // Call Ford-Fulkerson algorithm with missing source_node and sink_node
    req.method = "POST";
    req.path = "/request/fulfillment-flow";
    req.body = R"({"source_node": "A", "sink_node": "A"})";
    req.set_header("Content-Type", "application/json");
    httpController.handleRunFordFulkerson(req, res);

    string response_body = res.body;
    TEST_ASSERT_EQUAL_STRING("Error processing request: Source node and sink node cannot be the same",
                             response_body.c_str());
    TEST_ASSERT_EQUAL(400, res.status);
    // Verify that no result was saved in the mock repository
    TEST_ASSERT_EQUAL(0, mockRepo->mock_db.size());
}

void testcallFordFulkersonInvalidGraph() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    req.method = "POST";
    req.path = "/request/fulfillment-flow";
    req.body = R"({"source_node": "A", "sink_node": "B"})";
    req.set_header("Content-Type", "application/json");
    httpController.handleRunFordFulkerson(req, res);

    string response_body = res.body;
    TEST_ASSERT_EQUAL_STRING("Error executing algorithm: Source or sink node is invalid.", response_body.c_str());
    TEST_ASSERT_EQUAL(422, res.status);
    // Verify that no result was saved in the mock repository
    TEST_ASSERT_EQUAL(0, mockRepo->mock_db.size());
}

void testCallKaufmannMalgrangeInvalidGraph() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    req.method = "POST";
    req.path = "/request/critical-nodes";
    req.set_header("Content-Type", "application/json");
    httpController.handleRunKaufmannMalgrange(req, res);

    string response_body = res.body;
    TEST_ASSERT_EQUAL_STRING(
        "Error executing algorithm: Error: There must be at least two valid fulfillment center nodes in the graph.",
        response_body.c_str());
    TEST_ASSERT_EQUAL(422, res.status);
    // Verify that no result was saved in the mock repository
    TEST_ASSERT_EQUAL(0, mockRepo->mock_db.size());
}

void testCallKaufmannMalgrangeValidGraph() {
    auto mockRepo = std::make_shared<MockRepository>();
    auto myGraph = std::make_shared<Graph>();
    GraphLoader graphLoader(myGraph);
    auto algorithms = std::make_shared<Algorithms>(myGraph);
    HttpController httpController(graphLoader, "localhost", 8080, mockRepo, algorithms);
    httplib::Request req;
    httplib::Response res;

    // Load a valid graph with at least two fulfillment centers
    req.method = "POST";
    req.path = "/map";
    req.body = R"({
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
        "node_name": "West Fulfillment Center",
        "node_type": "fulfillment_center",
        "node_description": "Secondary food and medicine center",
        "node_location":{
            "latitude": 34.0522,
            "longitude": -118.2437
        },
        "node_tags": ["food", "medicine"],
        "is_secure": true,
        "is_active": true,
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
    httpController.handlePostMap(req, res);
    cout << res.body << endl;
    TEST_ASSERT_EQUAL(201, res.status);

    // Call Kaufmann-Malgrange algorithm
    req.method = "POST";
    req.path = "/request/fullfillment-circuit";
    req.set_header("Content-Type", "application/json");
    httpController.handleRunKaufmannMalgrange(req, res);

    string response_body = res.body;
    cout << response_body << '\n';

    TEST_ASSERT_EQUAL(200, res.status);
    TEST_ASSERT_EQUAL_STRING("Request processed and result saved successfully.", response_body.c_str());
}