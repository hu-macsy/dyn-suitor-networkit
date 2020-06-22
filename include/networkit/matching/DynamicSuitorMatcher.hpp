#ifndef DYNAMIC_SUITOR_HPP_
#define DYNAMIC_SUITOR_HPP_

#include <networkit/auxiliary/Log.hpp>
#include <networkit/matching/SuitorMatcher.hpp>

namespace NetworKit {

class DynamicSuitorMatcher final : public SuitorMatcher {
public:
    std::vector<node> affectedNodes, affectedNotInQueue;
    std::vector<unsigned char> affected;

    DynamicSuitorMatcher(const Graph &G) : SuitorMatcher(G) {
        affected.resize(G.upperNodeIdBound(), 0);
        affectedNodes.reserve(G.numberOfNodes());
        affectedNotInQueue.reserve(G.numberOfNodes());
    }

    void addBatch(const std::vector<WeightedEdge> &edges);
    bool addEdge(const WeightedEdge &edge);
    bool removeEdge(node u, node v);
    void doUpdate();

    void setAffected(node u);
    void findSuitorAfterUpdate(node current);
    void findSuitorAfterBatchUpdate(node current);
    std::stack<node> stack;

    index findNeighborIndex(index start, index end, node u, node target, edgeweight ew) const {
        const count originalStart = start, originalEnd = end;
        const auto &adjList = G->outEdges[u];
        const auto &weights = G->outEdgeWeights[u];
        while (start < end) {
            const index middle = (start + end) / 2;
            if (adjList[middle] == target) {
                start = middle;
                break;
            } else if (weights[middle] < ew)
                end = middle - 1;
            else if (weights[middle] > ew)
                start = middle + 1;
            else if (adjList[middle] < target)
                start = middle + 1;
            else
                end = middle - 1;
        }

        if (adjList[start] != target)
            INFO("Search failed: \n", adjList, " [", originalStart, ", ", originalEnd, "] ", target);
        assert(adjList[start] == target);
        return start;
    }

    void postProcess() {
        affectedNotInQueue.clear();
        affectedNodes.clear();
        std::fill(affected.begin(), affected.end(), 0);
    }
};

} // namespace NetworKit
#endif
