#include <cassert>

#include <networkit/matching/DynamicSuitorMatcher.hpp>

namespace NetworKit {

void DynamicSuitorMatcher::findAffectedAfterEdgeAdditions(
    const std::vector<GraphEvent> &additions) {
    std::fill(affected.begin(), affected.end(), 0);
    assert(affectedNodes.empty());

    const auto isBetterMatch = [&](node u, node v, edgeweight ew) -> bool {
        return suitor[u] == none || (ws[u] < ew || (ws[u] == ew && v < suitor[u]));
    };

    for (const auto &addition : additions) {
        assert(addition.type == GraphEvent::Type::EDGE_ADDITION);
        if (affected[addition.u] && affected[addition.v])
            continue;
        if (isBetterMatch(addition.u, addition.v, addition.w)
            && isBetterMatch(addition.v, addition.u, addition.w)) {
            setAffected(addition.u);
            setAffected(addition.v);
        }
    }
    INFO("Now affected:");
    G->forNodes([&](const auto u) {
        if (affected[u])
            INFO(u);
    });
}

void DynamicSuitorMatcher::findAffectedAfterEdgeRemovals(const std::vector<GraphEvent> &removals) {

    // Called at most once per node
    auto processNode = [&](const node u, const edgeweight weight) {
        if (!affected[u])
            setAffected(u);
        G->forNeighborsOf(u, [&](const node x) {
            if (affected[x])
                return;
            if (!M.isMatched(x))
                setAffected(x);
            else if (ws[x] < weight || (ws[x] == weight && M.mate(x) < u)) {
                setAffected(x);
                if (!affected[M.mate(x)])
                    setAffected(M.mate(x));
            }
        });
    };

    for (const auto &removal : removals) {
        assert(removal.type == GraphEvent::Type::EDGE_REMOVAL);
        // If edge not in the matching, ignore removal
        if (M.mate(removal.u) != removal.v)
            continue;
        const auto weight = ws[removal.u];
        processNode(removal.u, weight);
        processNode(removal.v, weight);
    }
}

void DynamicSuitorMatcher::doUpdate() {
#ifndef NDEBUG
    checkSortedEdges();
#endif
    while (!affectedNodes.empty()) {
        const auto u = affectedNodes.front();
        affectedNodes.pop();
        findSuitor(u, true);
    }
    G->forNodes([&](const auto u) {
        if (affected[u])
            matchSuitor(u);
    });
    checkMatching();
}

} /* namespace NetworKit */
