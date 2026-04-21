#include "httpController.hpp"

HttpController::HttpController(GraphLoader &loader, const std::string &host, int port,
                               std::shared_ptr<IRepository> mongoRepo)
    : m_mapLoader(loader)
    , m_host(host)
    , m_port(port)
    , m_repo(std::move(mongoRepo)) {

    graphActions();
}

void HttpController::graphActions() {

    // POST /map
    m_svr.Post("/map", [this](const httplib::Request &req, httplib::Response &res) { handlePostMap(req, res); });

    // POST /request/markets-path Bellman-Ford
    m_svr.Post("/request/markets-path",
               [this](const httplib::Request &req, httplib::Response &res) { handleRunBellmanFord(req, res); });

    // POST Ford-Fulkerson
    m_svr.Post("/request/fulfillment-circuit",
               [this](const httplib::Request &req, httplib::Response &res) { handleRunFordFulkerson(req, res); });

    // POST Kaufmann-Malgrange
    m_svr.Post("/fulfillment-flow",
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

    try {
        // call algorithm here later
        // testing dummy repo result
        nlohmann::json dummy_result = {
            {"algorithm", "Bellman-Ford"}, {"status", "success"}, {"data", {1, 2, 3, 4, 5}}, {"timestamp", 1713216000}};
        m_repo->saveResult(dummy_result);
        res.status = 200;
        res.set_content("Request processed and result saved successfully", "application/json");

    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error processing request: ") + e.what(), "application/json");
    }
}

void HttpController::handleRunFordFulkerson(const httplib::Request &req, httplib::Response &res) {

    try {
        // call algorithm here later
        // testing dummy repo result
        nlohmann::json dummy_result = {{"algorithm", "Ford-Fulkerson"},
                                       {"status", "success"},
                                       {"data", {1, 2, 3, 4, 5}},
                                       {"timestamp", 1713216000}};
        m_repo->saveResult(dummy_result);
        res.status = 200;
        res.set_content("Request processed and result saved successfully", "application/json");

    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error processing request: ") + e.what(), "application/json");
    }
}

void HttpController::handleRunKaufmannMalgrange(const httplib::Request &req, httplib::Response &res) {
    try {
        // call algorithm here later
        // testing dummy repo result
        nlohmann::json dummy_result = {{"algorithm", "Kaufmann-Malgrange"},
                                       {"status", "success"},
                                       {"data", {1, 2, 3, 4, 5}},
                                       {"timestamp", 1713216000}};
        m_repo->saveResult(dummy_result);
        res.status = 200;
        res.set_content("Request processed and result saved successfully", "application/json");

    } catch (const std::exception &e) {
        res.status = 500;
        res.set_content(std::string("Error processing request: ") + e.what(), "application/json");
    }
}

void HttpController::handleGetResults(const httplib::Request &req, httplib::Response &res) {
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