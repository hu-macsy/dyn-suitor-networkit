/*
 *  SuitorMatcher.h
 *
 *  Created on: 27.08.2019
 *  Author: Michal Boron
 */

#ifndef SUITORMATCHER_H_
#define SUITORMATCHER_H_

#include <algorithm>
#include <unordered_set>
#include <vector>
#include <queue>

#include <networkit/matching/Matcher.hpp>

namespace NetworKit {

/**
 * @ingroup matching
 * Suitor matching finding algorithm
 */
class SuitorMatcher : public Matcher {
protected:
    std::queue<node> affectedNodes;
    void setAffected(node u) {
        if (!affected[u]) {
            affected[u] = 1;
            affectedNodes.push(u);
        }
    }
    // Original suboptimal implementation
    void findSuitorOriginal(node u);
    // Implementation with sorted adjlists
    void findSuitor(node u, bool updateIterator = false);
    void matchSuitor(node v);
    void init();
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

#ifndef NDEBUG
    // Debugging methods
    void checkMatching() const;
    void checkSortedEdges() const;
#endif

public:
    SuitorMatcher(const Graph &G);

    void run() override;

    // Run original suboptimal implementation
    void runOriginal();

    std::vector<node> suitor;
    std::vector<edgeweight> ws;
    std::vector<index> neighborIterators;
    std::vector<unsigned char> affected;

    void sanityCheck() const {
        const auto matching = getMatching();
        G->forNodes([&](const auto u) {
            if (!matching.isMatched(u)) {
                if (neighborIterators[u] != G->degree(u))
                    INFO("error in node ", u);
                assert(neighborIterators[u] == G->degree(u));
                assert(ws[u] == 0);
                assert(suitor[u] == none);
                G->forNeighborsOf(u, [&](const node v, const edgeweight ew) {
                    assert(matching.isMatched(v));
                    const node mv = suitor[v];
                    assert(G->weight(v, mv) > ew || mv < u);
                });
            }
        });
        G->forEdges([&](const node u, const node v) {
            assert(matching.isMatched(u) || matching.isMatched(v));
        });
    }
}; // namespace NetworKit

} /* namespace NetworKit */
#endif /* SUITORMATCHER_H_ */
