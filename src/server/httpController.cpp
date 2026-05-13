#include "httpController.hpp"

HttpController::HttpController(GraphLoader &loader, const std::string &host, int port,
                               std::shared_ptr<IRepository> mongoRepo, std::shared_ptr<Algorithms> algorithms)
    : m_mapLoader(loader)
    , m_host(host)
    , m_port(port)
    , m_repo(std::move(mongoRepo))
    , m_algorithms(std::move(algorithms)) {

    graphActions();
}

HttpController::~HttpController() {
    // placeholder
}

void HttpController::graphActions() {

    // POST /map
    m_svr.Post("/map", [this](const httplib::Request &req, httplib::Response &res) { handlePostMap(req, res); });

    // POST /request/markets-path Bellman-Ford
    m_svr.Post("/request/markets-path",
               [this](const httplib::Request &req, httplib::Response &res) { handleRunBellmanFord(req, res); });

    // POST Ford-Fulkerson
    m_svr.Post("/request/fulfillment-flow",
               [this](const httplib::Request &req, httplib::Response &res) { handleRunFordFulkerson(req, res); });

    // POST Kaufmann-Malgrange
    m_svr.Post("/request/fulfillment-circuit",
               [this](const httplib::Request &req, httplib::Response &res) { handleRunKaufmannMalgrange(req, res); });

    // GET /results/
    m_svr.Get("/results", [this](const httplib::Request &req, httplib::Response &res) { handleGetResults(req, res); });
}

void HttpController::handlePostMap(const httplib::Request &req, httplib::Response &res) {
    auto result = m_mapLoader.loadFromRawString(req.body);

    if (result.success) {
        res.status = 201;
        res.set_content(result.message, "application/json");
    } else {
        res.status = 400;
        res.set_content(result.errorMessage, "application/json");
    }
}

void HttpController::handleRunBellmanFord(const httplib::Request &req, httplib::Response &res) {
    if (req.body.empty()) {
        res.status = 400;
        res.set_content("Error processing request: Request body is empty", "application/json");
        return;
    }
    try {
        nlohmann::json sourceNodeJson = nlohmann::json::parse(req.body);
        if (sourceNodeJson.find("source_node") == sourceNodeJson.end() || !sourceNodeJson["source_node"].is_string()) {
            res.status = 400;
            res.set_content(
                "Error processing request: Invalid request body: 'source_node' field is missing or not a string",
                "application/json");
            return;
        }
        std::string sourceNode = sourceNodeJson["source_node"];

        Result results = m_algorithms->runBellmanFord(sourceNode);

        nlohmann::json jsonResult = {{"algorithm", "Bellman-Ford"},
                                     {"status", results.success ? "success" : "failure"},
                                     {"source_node", results.sourceNode},
                                     {"distances", results.distances},
                                     {"execution_time_ms", results.executionTime},
                                     {"timestamp", results.timeStamp},
                                     {"error_message", results.errorMessage},
                                     {"nodes_processed", results.numberOfNodes},
                                     {"edges_processed", results.numberOfEdges}};

        if (results.success) {
            res.status = 200;
            res.set_content("Request processed and result saved successfully.", "application/json");
            m_repo->saveResult(jsonResult); // Save only if the algorithm execution was successful
        } else {
            res.status = 422; // Unprocessable Entity
            res.set_content(std::string("Error executing algorithm: ") + results.errorMessage, "application/json");
        }

    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error processing request: ") + e.what(), "application/json");
    }
}

void HttpController::handleRunFordFulkerson(const httplib::Request &req, httplib::Response &res) {

    if (req.body.empty()) {
        res.status = 400;
        res.set_content("Error processing request: Request body is empty", "application/json");
        return;
    }
    try {
        nlohmann::json requestJson = nlohmann::json::parse(req.body);
        if (requestJson.find("source_node") == requestJson.end() || !requestJson["source_node"].is_string() ||
            requestJson.find("sink_node") == requestJson.end() || !requestJson["sink_node"].is_string()) {
            res.status = 400;
            res.set_content("Error processing request: Invalid request body: 'source_node' and/or 'sink_node' fields "
                            "are missing or not strings",
                            "application/json");
            return;
        }
        std::string sourceNode = requestJson["source_node"];
        std::string sinkNode = requestJson["sink_node"];

        if (sourceNode == sinkNode) {
            res.status = 400;
            res.set_content("Error processing request: Source node and sink node cannot be the same",
                            "application/json");
            return;
        }

        Result results = m_algorithms->runFordFulkerson(sourceNode, sinkNode);

        nlohmann::json jsonResult = {{"algorithm", "Ford-Fulkerson"},
                                     {"status", results.success ? "success" : "failure"},
                                     {"source_node", results.sourceNode},
                                     {"sink_node", results.sinkNode},
                                     {"max_flow", results.maxFlow},
                                     {"execution_time_ms", results.executionTime},
                                     {"timestamp", results.timeStamp},
                                     {"error_message", results.errorMessage},
                                     {"nodes_processed", results.numberOfNodes},
                                     {"edges_processed", results.numberOfEdges}};

        if (results.success) {
            res.status = 200;
            res.set_content("Request processed and result saved successfully.", "application/json");
            m_repo->saveResult(jsonResult);
        } else {
            res.status = 422; // Unprocessable Entity
            res.set_content(std::string("Error executing algorithm: ") + results.errorMessage, "application/json");
        }

    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error processing request: ") + e.what(), "application/json");
    }
}

void HttpController::handleRunKaufmannMalgrange(const httplib::Request & /*req*/, httplib::Response &res) {

    try {

        Result results = m_algorithms->runKaufmannMalgrange();
        json jsonResult = {{"algorithm", "Kaufmann-Malgrange"},
                           {"status", results.success ? "success" : "failure"},
                           {"execution_time_ms", results.executionTime},
                           {"timestamp", results.timeStamp},
                           {"message", results.errorMessage},
                           {"nodes_processed", results.numberOfNodes},
                           {"edges_processed", results.numberOfEdges}};

        if (results.success) {
            res.status = 200;
            res.set_content("Request processed and result saved successfully.", "application/json");
            m_repo->saveResult(jsonResult);
        } else {
            res.status = 422; // Unprocessable Entity
            res.set_content(std::string("Error executing algorithm: ") + results.errorMessage, "application/json");
        }

    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error processing request: ") + e.what(), "application/json");
    }
}

void HttpController::handleGetResults(const httplib::Request & /*req*/, httplib::Response &res) {
    try {
        auto history = m_repo->getHistory();
        res.status = 200;
        res.set_content(history.dump(), "application/json");
    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error retrieving results: ") + e.what(), "application/json");
    }
}

void HttpController::start() {
    std::cout << "Starting HTTP server on " << m_host << ":" << m_port << "...\n";
    m_svr.listen(m_host.c_str(), m_port);
}

void HttpController::stop() {
    m_svr.stop();
}