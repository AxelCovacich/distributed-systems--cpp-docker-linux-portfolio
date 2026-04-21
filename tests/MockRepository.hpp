#ifndef MOCK_REPOSITORY_HPP
#define MOCK_REPOSITORY_HPP

#include "IRepository.hpp"
#include <vector>

class MockRepository : public IRepository {
  public:
    std::vector<nlohmann::json> mock_db;

    // Simulate saving a result by adding it to the mock database vector
    void saveResult(const nlohmann::json &result) override {
        mock_db.push_back(result);
    }

    // Simulate retrieval of history by returning all saved results
    nlohmann::json getHistory() override {
        nlohmann::json results = nlohmann::json::array();
        for (const auto &item : mock_db) {
            results.push_back(item);
        }
        return results;
    }
};

#endif