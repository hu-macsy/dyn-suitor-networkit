#include <cassert>

#include <networkit/matching/DynamicSuitorMatcher.hpp>

namespace NetworKit {

void DynamicSuitorMatcher::findAffectedAfterEdgeAdditions(
    const std::vector<GraphEvent> &additions) {
    std::fill(affected.begin(), affected.end(), 0);
    affectedNodes.clear();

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

void DynamicSuitorMatcher::findSuitorAfterUpdate(node current) {
    bool done = false;

    do {

        node partner = suitor[current];
        edgeweight heaviest = ws[current];

        for (auto &iter = neighborIterators[current]; iter < G->degree(current); ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (weight >= heaviest
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                partner = v;
                heaviest = weight;
                ++iter;
                break;
            }
        }

        done = true;

        if (partner != none
            && (heaviest > ws[partner] || (heaviest == ws[partner] && current < suitor[partner]))) {
            const node y = suitor[partner];
            suitor[partner] = current;
            ws[partner] = heaviest;

            // if the current vertex already has a suitor
            if (y != none) {
                if (!affected[partner]) {
                    suitor[y] = none;
                    ws[y] = 0;
                    neighborIterators[partner] = findNeighborIndex(
                        0, neighborIterators[partner] - 1, partner, current, heaviest);
                    assert(G->outEdges[partner][neighborIterators[partner]] == current);
                    setAffected(partner);
                }
                current = y;
                done = false;
            } else {
                neighborIterators[partner] =
                    findNeighborIndex(0, G->degree(partner) - 1, partner, current, heaviest) + 1;
                suitor[current] = partner;
                ws[current] = heaviest;
                affected[partner] = 1;
                affectedNotInQueue.push_back(partner);
            }
        }
    } while (!done);
}

void DynamicSuitorMatcher::doUpdate() {
#ifndef NDEBUG
    checkSortedEdges();
#endif
    for (index i = 0; i < affectedNodes.size(); ++i)
        findSuitorAfterUpdate(affectedNodes[i]);

    for (const node u : affectedNodes)
        matchSuitor(u);
    for (const node u : affectedNotInQueue)
        matchSuitor(u);
    checkMatching();
}

} /* namespace NetworKit */
