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
public:
    // Original suboptimal implementation
    void findSuitorOriginal(node u);
    // Implementation with sorted adjlists
    void findSuitor(node u);

    void sanityCheck() const;
    void checkMatching() const;
#ifndef NDEBUG
    // Debugging methods
    void checkSortedEdges() const;
#endif

    SuitorMatcher(const Graph &G);

    void run() override;
    void buildMatching();

    // Run original suboptimal implementation
    void runOriginal();

    std::vector<node> suitor;
    std::vector<edgeweight> ws;
    std::vector<index> neighborIterators;
};

} /* namespace NetworKit */
#endif /* SUITORMATCHER_H_ */
