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
        affected[u] = true;
        affectedNodes.push_back(u);
    }

    void updateNodesInStack() {
        while (affectedNodes.size() > 1) {
            const node top = affectedNodes.back();
            const node suitorTop = suitor[top];
            affectedNodes.pop_back();
            if (suitor[top] != none) {
                assert(suitor[suitorTop] > top);
                suitor[suitorTop] = top;
                ws[suitorTop] = ws[top];
                affected[suitorTop] = false;
            }
            affected[top] = false;
        }
    }

    bool isBetterMatch(node u, node v, edgeweight ew) const noexcept {
        return suitor[u] == none || (ws[u] < ew || (ws[u] == ew && v < suitor[u]));
    }

    bool partnerIteratorNeedsUpdate(node current, node partner, edgeweight heaviest) const noexcept;

public:
    DynamicSuitorMatcher(const Graph &G) : SuitorMatcher(G) {
        affected.resize(G.upperNodeIdBound());
        inPath.resize(G.upperNodeIdBound());
        affectedNodes.reserve(G.numberOfNodes());
        affectedNotInQueue.reserve(G.numberOfNodes());
    }

    std::vector<node> affectedNodes, affectedNotInQueue;
    std::vector<bool> affected, inPath;
    count handledEdges = 0;

    void addBatch(const std::vector<WeightedEdge> &edges);
    void removeBatch(const std::vector<Edge> &edges);
    void addEdge(const WeightedEdge &edge);
    void removeEdge(node u, node v);

    void findSuitorAfterEdgeUpdate(node current);

    index findNeighborIndex(index start, index end, node u, node target, edgeweight ew) const {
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
