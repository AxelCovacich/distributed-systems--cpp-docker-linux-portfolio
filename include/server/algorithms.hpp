#ifndef ALGORITHMS_HPP
#define ALGORITHMS_HPP

#include "graph.hpp"
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

struct Result {

    bool success;
    string algorithm;
    double executionTime;
    int numberOfNodes;
    int numberOfEdges;
    string timeStamp;
    string errorMessage;
    // bellman ford
    string sourceNode;
    map<string, double> distances;
};

class Algorithms {
  public:
    Algorithms(shared_ptr<Graph> graph);
    Result runBellmanFord(string sourceNode);
    Result runFordFulkerson();
    Result runKaufmannMalgrange();

  private:
    shared_ptr<Graph> m_graph;
};

#endif // ALGORITHMS_HPP