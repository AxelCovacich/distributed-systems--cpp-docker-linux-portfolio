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
    TEST_ASSERT_EQUAL(1, response_json.size());
}