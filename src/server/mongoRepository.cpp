#include "mongoRepository.hpp"
#include <bsoncxx/builder/stream/document.hpp>
#include <bsoncxx/json.hpp>

MongoRepository::MongoRepository(const std::string &uri_str, const std::string &db_name,
                                 const std::string &collection_name)
    : m_client(mongocxx::uri(uri_str)) {

    m_collection = m_client[db_name][collection_name];
    try {

        auto admin_db = m_client["admin"];
        auto ping_cmd = bsoncxx::builder::stream::document{} << "ping" << 1 << bsoncxx::builder::stream::finalize;

        admin_db.run_command(ping_cmd.view());

        std::cout << "✅ [Mongo] ¡Ping successful! Conection established correctly.\n";
    } catch (const std::exception &e) {
        std::cerr << "❌ [Mongo] Conection error trying to ping: " << e.what() << "\n";
    }
}

MongoRepository::~MongoRepository() {
    // The mongocxx::client destructor will automatically clean up the connection pool and close connections.
    // std::cout << "MongoRepository destructor called. Cleaning up MongoDB client resources.\n";
}

void MongoRepository::saveResult(const nlohmann::json &result) {
    // json to bson conversion using bsoncxx
    auto bson_doc = bsoncxx::from_json(result.dump());
    m_collection.insert_one(bson_doc.view());
}

nlohmann::json MongoRepository::getHistory() {
    // retrieve mongo db collection
    nlohmann::json history = nlohmann::json::array(); // Create empty array

    auto cursor = m_collection.find({}); // Find all documents in the collection
    for (const auto &doc : cursor) {
        // Convert bsoncxx document to json string and then parse it to nlohmann::json
        std::string json_str = bsoncxx::to_json(doc);
        auto json_doc = nlohmann::json::parse(json_str);
        json_doc.erase("_id"); // Remove the MongoDB internal _id field
        history.push_back(json_doc);
    }
    return history;
}