#include <cassert>

#include <networkit/matching/DynamicSuitorMatcher.hpp>

namespace NetworKit {

bool DynamicSuitorMatcher::partnerIteratorNeedsUpdate(node current, node partner,
                                                      edgeweight heaviest) const noexcept {
    if (neighborIterators[partner] >= G->degree(partner))
        return true;
    const double iteratorWeight = G->outEdgeWeights[partner][neighborIterators[partner]];
    if (heaviest > iteratorWeight)
        return true;
    if (heaviest == iteratorWeight && G->outEdges[partner][neighborIterators[partner]] > current)
        return true;
    return false;
};

void DynamicSuitorMatcher::addEdge(const WeightedEdge &edge) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    if (isBetterMatch(edge.u, edge.v, edge.weight) && isBetterMatch(edge.v, edge.u, edge.weight)) {
        affected[edge.u] = true;
        findSuitorAfterEdgeUpdate(edge.u);
        updateNodesInStack();
        affectedNodes.clear();
        std::fill(affected.begin(), affected.end(), false);

        affected[edge.v] = true;
        findSuitorAfterEdgeUpdate(edge.v);
        updateNodesInStack();
        suitor[edge.u] = edge.v;
        suitor[edge.v] = edge.u;

        handledEdges = 1;
    }
}

void DynamicSuitorMatcher::addBatch(const std::vector<WeightedEdge> &edges) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    handledEdges = 0;
    for (const auto &edge : edges) {
        if (!isBetterMatch(edge.u, edge.v, edge.weight)
            || !isBetterMatch(edge.v, edge.u, edge.weight))
            continue;

        // We do not need to fill in the first iteration
        if (handledEdges > 0) {
            std::fill(affected.begin(), affected.end(), false);
            affectedNodes.clear();
        }

        neighborIterators[edge.u] =
            findNeighborIndex(0, neighborIterators[edge.u] - 1, edge.u, edge.v, edge.weight);

        affected[edge.u] = true;
        findSuitorAfterEdgeUpdate(edge.u);
        updateNodesInStack();

        affectedNodes.clear();
        std::fill(affected.begin(), affected.end(), false);

        affected[edge.v] = true;
        findSuitorAfterEdgeUpdate(edge.v);
        updateNodesInStack();

        suitor[edge.u] = edge.v;
        suitor[edge.v] = edge.u;

        ++handledEdges;

#ifndef NDEBUG
        G->forNodes([&](node u) {
            if (suitor[u] == none)
                return;
            if (u != suitor[suitor[u]]) {
                INFO("Added edge ", edge.u, " ", edge.v);
                INFO("Mismatching suitors for node ", u, ": ", suitor[u], " -- ",
                     suitor[suitor[u]]);
            }
            assert(u == suitor[suitor[u]]);
        });
#endif
    }
}

void DynamicSuitorMatcher::removeEdge(node u, node v) {
#ifndef NDEBUG
    checkSortedEdges();
#endif
    assert(!G->hasEdge(u, v));
    if (suitor[u] == v) {
        suitor[u] = suitor[v] = none;
        ws[u] = ws[v] = 0;
        neighborIterators[u] = neighborIterators[v] = 0;

        affected[u] = affected[v] = true;
        affectedNodes.push_back(u);
        findSuitorAfterEdgeUpdate(u);
        updateNodesInStack();
        affectedNodes.clear();
        std::fill(affected.begin(), affected.end(), false);

        affected[v] = true;
        affectedNodes.push_back(v);
        findSuitorAfterEdgeUpdate(v);
        updateNodesInStack();

        ++handledEdges;
    }
}

void DynamicSuitorMatcher::removeBatch(const std::vector<Edge> &edges) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    handledEdges = 0;
    for (const auto &edge : edges) {
        assert(!G->hasEdge(edge.u, edge.v));
        if (suitor[edge.u] == edge.v) {

            if (handledEdges > 0) {
                affectedNodes.clear();
                std::fill(affected.begin(), affected.end(), false);
            }

            suitor[edge.u] = suitor[edge.v] = none;
            ws[edge.u] = ws[edge.v] = 0;
            neighborIterators[edge.u] = neighborIterators[edge.v] = 0;

            affected[edge.u] = affected[edge.v] = true;
            affectedNodes.push_back(edge.u);
            findSuitorAfterEdgeUpdate(edge.u);
            updateNodesInStack();
            affectedNodes.clear();
            std::fill(affected.begin(), affected.end(), false);

            affected[edge.v] = true;
            affectedNodes.push_back(edge.v);
            findSuitorAfterEdgeUpdate(edge.v);
            updateNodesInStack();

            ++handledEdges;
#ifndef NDEBUG
            G->forNodes([&](node u) {
                if (suitor[u] == none)
                    return;
                if (u != suitor[suitor[u]])
                    INFO("Error in node ", u, ": ", suitor[u], " ", suitor[suitor[u]]);
                assert(u == suitor[suitor[u]]);
            });
#endif
        }
    }
}

void DynamicSuitorMatcher::findSuitorAfterEdgeUpdate(node current) {
    bool done = false;

    do {
        node partner = suitor[current];
        edgeweight heaviest = ws[current];
        const count degCurrent = G->degree(current);

        bool foundNewPartner = false;
        for (index &iter = neighborIterators[current]; iter < degCurrent; ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (weight >= heaviest && !affected[v]
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                partner = v;
                heaviest = weight;
                ++iter;
                foundNewPartner = true;
                break;
            }
        }

        done = true;

        if (foundNewPartner) {
            // This check was totally useless..?
            //            && (heaviest > ws[partner] || (heaviest == ws[partner] && current <
            //            suitor[partner]))) {
            assert(heaviest > ws[partner]
                   || (heaviest == ws[partner] && current < suitor[partner]));
            const node y = suitor[partner];
            suitor[partner] = current;
            ws[partner] = heaviest;

            if (!affected[partner]) {
                if (partnerIteratorNeedsUpdate(current, partner, heaviest))
                    neighborIterators[partner] = findNeighborIndex(
                        0, neighborIterators[partner] - 1, partner, current, heaviest);
                setAffected(partner);
            } else {
                affected[current] = false;
                affected[partner] = false;
            }

            // if the current vertex already has a suitor
            if (y != none) {
                affected[y] = true;
                suitor[y] = none;
                ws[y] = 0;
                current = y;
                done = false;
            }
        } else
            affected[current] = false;
    } while (!done);
}

} // namespace NetworKit
