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

#include <networkit/matching/Matcher.hpp>

namespace NetworKit {

/**
 * @ingroup matching
 * Suitor matching finding algorithm
 */
class SuitorMatcher : public Matcher {
protected:
    // Original suboptimal implementation
    void findSuitorOriginal(node u);
    // Implementation with sorted adjlists
    void findSuitor(node u);
    void matchSuitor(node v);
    void init();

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
