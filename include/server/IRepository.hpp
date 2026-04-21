#ifndef IREPOSITORY_HPP
#define IREPOSITORY_HPP
#include <nlohmann/json.hpp>

class IRepository {
  public:
    virtual ~IRepository() = default;
    virtual void saveResult(const nlohmann::json &result) = 0;
    virtual nlohmann::json getHistory() = 0;
};

#endif // IREPOSITORY_HPP