#ifndef DYNAMIC_SUITOR_HPP_
#define DYNAMIC_SUITOR_HPP_

#include <networkit/auxiliary/Log.hpp>
#include <networkit/dynamics/GraphEvent.hpp>
#include <networkit/matching/SuitorMatcher.hpp>

namespace NetworKit {

class DynamicSuitorMatcher final : public SuitorMatcher {

public:
    DynamicSuitorMatcher(const Graph &G) : SuitorMatcher(G) {
        affected.resize(G.upperNodeIdBound(), 0);
    }

    void findAffectedAfterEdgeAdditions(const std::vector<GraphEvent> &additions);
    void findAffectedAfterEdgeRemovals(const std::vector<GraphEvent> &removals);
    void doUpdate();
};
} // namespace NetworKit
#endif
