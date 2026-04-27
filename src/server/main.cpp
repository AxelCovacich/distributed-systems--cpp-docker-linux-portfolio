#include "algorithms.hpp"
#include "config.hpp"
#include "configValidator.hpp"
#include "graph.hpp"
#include "graphLoader.hpp"
#include "httpController.hpp"
#include "mongoRepository.hpp"
#include "server.hpp"
#include "storage.hpp"
#include "trafficReporter.hpp"
#include <csignal>
#include <cstdlib> // For atoi
#include <iostream>
#include <mongocxx/instance.hpp>

using namespace std;

void signal_handler(int signum);

/**
 * @brief Main entry point for the Logistics Server.
 *
 * This executable initializes and runs the TCP server. It requires a port
 * number as a command-line argument. The server will listen indefinitely
 * for client connections until the process is terminated.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of command-line arguments. Expects "./server <port>".
 * @return 0 on successful shutdown, 1 on initialization error.
 */

int main(int argc, char *argv[]) {

    const std::vector<std::string> args(argv, argv + argc); // vector that contains all the elements of the command line

    if (!ConfigValidator::validateArguments(args)) {
        return 1;
    }

    std::unique_ptr<Server> server = nullptr; // smart pointer to server lives in the stack to control the server
                                              // object
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGQUIT, signal_handler);

    try {

        Config config(args);
        TrafficReporter trafficReporter;
        SystemClock clock;
        Storage storage(config.getDbPath());
        storage.initializeSchema();
        Logger logger(storage, clock, cerr, config);
        logger.openLogFile(config.getLogPath());

        mongocxx::instance
            instance{}; // Initialize the MongoDB driver (must be done before using any MongoDB functionality)
        std::shared_ptr<IRepository> repo = std::make_shared<MongoRepository>(
            config.getMongoUri(), config.getMongoDatabaseName(), config.getMongoCollectionName());
        auto myGraph = make_shared<Graph>();
        GraphLoader graphLoader(myGraph);
        std::shared_ptr<Algorithms> algorithms = std::make_shared<Algorithms>(move(myGraph));
        auto httpController = std::make_unique<HttpController>(graphLoader, config.getHttpHost(), config.getHttpPort(),
                                                               move(repo), algorithms);
        logger.log(LogLevel::INFO, "Main", "Core services initialized.");

        // making a server object on the heap, controlled by smart pointer server
        server = std::make_unique<Server>(config, clock, storage, logger, trafficReporter, move(httpController));
        logger.log(LogLevel::INFO, "Main", "Server successfully started. Running loop...");
        cout << "  ✅ Server successfully started ✅ . Running loop...\n";
        server->run();

    } catch (const exception &e) {
        std::cerr << " ❌ CRITICAL SERVER FAILURE ❌: " << e.what() << "\n";
        return 1;
    }

    return 0;
}