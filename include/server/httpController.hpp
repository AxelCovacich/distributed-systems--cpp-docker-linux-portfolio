#ifndef HTPPCONTROLLER_HPP
#define HTPPCONTROLLER_HPP

#include "algorithms.hpp"
#include "graphLoader.hpp"
#include "httplib.h"
#include "mongoRepository.hpp"

class HttpController {
  public:
    /** @brief Constructor for the HttpController class.
     * @param loader A reference to a GraphLoader instance that will be used to load graph data.
     * @param host The host address to listen on.
     * @param port The port to listen on.
     * @param mongoRepo A shared pointer to a MongoRepository instance that will be used to interact with the MongoDB.
     * @param algorithms A reference to an Algorithms instance that will be used to execute graph algorithms.
     */
    HttpController(GraphLoader &loader, const std::string &host, int port, std::shared_ptr<IRepository> mongoRepo,
                   std::shared_ptr<Algorithms> algorithms);

    ~HttpController();

    /** @brief Manages the http requests to execute graph operations.
     */
    void graphActions();

    /** @brief Starts the HTTP server.
     * This method will block the calling thread and start listening for incoming HTTP requests on the specified host
     * and port.
     */
    void start();

    /** @brief Stops the HTTP server.
     * This method will stop the server from listening for incoming requests and will unblock the thread that called
     * start().
     */
    void stop();

    void handlePostMap(const httplib::Request &req, httplib::Response &res);
    void handleRunBellmanFord(const httplib::Request &req, httplib::Response &res);
    void handleRunFordFulkerson(const httplib::Request &req, httplib::Response &res);
    void handleRunKaufmannMalgrange(const httplib::Request &req, httplib::Response &res);
    void handleGetResults(const httplib::Request &req, httplib::Response &res);

  private:
    httplib::Server m_svr;
    GraphLoader &m_mapLoader;
    std::string m_host;
    int m_port;
    std::shared_ptr<IRepository> m_repo;
    std::shared_ptr<Algorithms> m_algorithms;
};

#endif // HTPPCONTROLLER_HPP