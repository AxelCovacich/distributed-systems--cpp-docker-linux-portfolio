#ifndef MONGOREPOSITORY_HPP
#define MONGOREPOSITORY_HPP

#include "IRepository.hpp"
#include <memory>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>

class MongoRepository : public IRepository {

  public:
    /**
     * Constructor that initializes the MongoDB client and collection based on the provided URI.
     *
     * @param uri_str The MongoDB URI string to connect to the database.
     * @param db_name The name of the database.
     * @param collection_name The name of the collection.
     */
    explicit MongoRepository(const std::string &uri_str, const std::string &db_name,
                             const std::string &collection_name);

    /**
     * Function that saves an algorithm result to the MongoDB collection
     * @param result The result to be saved.
     */
    void saveResult(const nlohmann::json &result) override;

    nlohmann::json getHistory() override;

    ~MongoRepository();

  private:
    mongocxx::client m_client;
    mongocxx::collection m_collection;
};

#endif // MONGOREPOSITORY_HPP