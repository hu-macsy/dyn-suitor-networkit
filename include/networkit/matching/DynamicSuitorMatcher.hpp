#ifndef DYNAMIC_SUITOR_HPP_
#define DYNAMIC_SUITOR_HPP_

#include <networkit/auxiliary/Log.hpp>
#include <networkit/matching/SuitorMatcher.hpp>

namespace NetworKit {

// TODO: use stack also for single edge insertions, and get rid fo affectedNotInQueue
// Remove all code aimed to enable multiple runs
class DynamicSuitorMatcher final : public SuitorMatcher {

    void setAffected(node u) {
        assert(!affected[u]);
        affected[u] = 1;
        affectedNodes.push_back(u);
    }

    bool isBetterMatch(node u, node v, edgeweight ew) const noexcept {
        return suitor[u] == none || (ws[u] < ew || (ws[u] == ew && v < suitor[u]));
    }

public:
    DynamicSuitorMatcher(const Graph &G, bool allocateForBatch = false) : SuitorMatcher(G) {
        affected.resize(G.upperNodeIdBound(), 0);
        affectedNodes.reserve(G.numberOfNodes());
        affectedNotInQueue.reserve(G.numberOfNodes());
        if (allocateForBatch) {
            heaviestAddedNode.resize(G.upperNodeIdBound());
            heaviestAddedWeight.resize(G.upperNodeIdBound(), -1.);
            inPath.resize(G.upperNodeIdBound(), false);
        }
    }

    std::vector<node> affectedNodes, affectedNotInQueue;
    std::vector<unsigned char> affected;
    std::vector<bool> inPath;

    // Only used for batch insertions
    std::vector<double> heaviestAddedWeight;
    std::vector<node> heaviestAddedNode;


    void addBatch(const std::vector<WeightedEdge> &edges);
    void removeBatch(const std::vector<Edge> &edges);
    void addEdge(const WeightedEdge &edge);
    bool removeEdge(node u, node v);
    void doUpdate();

    void findSuitorAfterEdgeInsertion(node current);
    void findSuitorAfterBatchUpdate(node current);
    void findSuitorAfterBatchRemoval(node current);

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

        assert(adjList[start] == target);
        return start;
    }

};

} // namespace NetworKit
#endif
