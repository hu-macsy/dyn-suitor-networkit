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

    bool addEdge(const WeightedEdge &edge);
    void findAffectedAfterEdgeRemovals(const std::vector<Edge> &removals);
    void doUpdate();

    void setAffected(node u);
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

        assert(adjList[start] == target);
        return start;
    }

    void postProcess() {
        const auto m = getMatching();
        G->forNodes([&](const auto u) {
            if (m.isMatched(u)) {
                if (neighborIterators[u] != suitor[u])
                    neighborIterators[u] =
                        findNeighborIndex(0, G->degree(u) - 1, u, m.mate(u), G->weight(u, m.mate(u)));
            } else {
                ws[u] = 0;
                suitor[u] = none;
                neighborIterators[u] = G->degree(u);
            }
        });
        affectedNotInQueue.clear();
        affectedNodes.clear();
        std::fill(affected.begin(), affected.end(), 0);
    }
};

} // namespace NetworKit
#endif
