#ifndef DYNAMIC_SUITOR_HPP_
#define DYNAMIC_SUITOR_HPP_

#include <networkit/auxiliary/Log.hpp>
#include <networkit/dynamics/GraphEvent.hpp>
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

    void findAffectedAfterEdgeAdditions(const std::vector<GraphEvent> &additions);
    void findAffectedAfterEdgeRemovals(const std::vector<GraphEvent> &removals);
    void doUpdate();

    void setAffected(node u) {
        if (!affected[u]) {
            affected[u] = 1;
            affectedNodes.push_back(u);
        }
    }

    void findSuitorAfterUpdate(node current);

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

        return start;
    }
};
} // namespace NetworKit
#endif
