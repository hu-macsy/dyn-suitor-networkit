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
        setAffected(edge.u);
        while (!affectedNodes.empty()) {
            const node top = affectedNodes.back();
            affectedNodes.pop_back();
            findSuitorAfterEdgeInsertion(top);
        }
    }
}

void DynamicSuitorMatcher::addBatch(const std::vector<WeightedEdge> &edges) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    INFO("Adding batch of ", edges.size(), " edges.");

    for (const auto &edge : edges) {
        if (!isBetterMatch(edge.u, edge.v, edge.weight)
            || !isBetterMatch(edge.v, edge.u, edge.weight))
            continue;

        std::fill(affected.begin(), affected.end(), false);
        neighborIterators[edge.u] =
            findNeighborIndex(0, neighborIterators[edge.u] - 1, edge.u, edge.v, edge.weight);
        setAffected(edge.u);
        do {
            const node top = affectedNodes.back();
            affectedNodes.pop_back();
            findSuitorAfterEdgeInsertion(top);
        } while (!affectedNodes.empty());

#ifndef NDEBUG
        G->forNodes([&](node u) {
            if (suitor[u] == none)
                return;
            if (u != suitor[suitor[u]])
                INFO("Mismatching suitors for node ", u, ": ", suitor[u], " -- ",
                     suitor[suitor[u]]);
            assert(u == suitor[suitor[u]]);
        });
#endif
    }
}

bool DynamicSuitorMatcher::removeEdge(node u, node v) {
#ifndef NDEBUG
    checkSortedEdges();
#endif
    if (suitor[u] == v) {
        setAffected(u);
        setAffected(v);
        suitor[u] = suitor[v] = none;
        ws[u] = ws[v] = 0;
        neighborIterators[u] = neighborIterators[v] = 0;
        do {
            const node top = affectedNodes.back();
            affectedNodes.pop_back();
            findSuitorAfterEdgeRemoval(top);
        } while (!affectedNodes.empty());

        return true;
    }

    return false;
}

void DynamicSuitorMatcher::removeBatch(const std::vector<Edge> &edges) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    print = true;
    for (const auto &edge : edges) {
        if (suitor[edge.u] == edge.v) {
            affectedNodes.clear();
            std::fill(affected.begin(), affected.end(), false);

            INFO("Handling edge ", edge.u, " ", edge.v);
            setAffected(edge.u);
            setAffected(edge.v);
            suitor[edge.u] = suitor[edge.v] = none;
            ws[edge.u] = ws[edge.v] = 0;
            neighborIterators[edge.u] = neighborIterators[edge.v] = 0;
            do {
                const node top = affectedNodes.back();
                affectedNodes.pop_back();
                findSuitorAfterEdgeRemoval(top);
            } while (!affectedNodes.empty());

#ifndef NDEBUG
            G->forNodes([&](node u) {
                if (suitor[u] == none)
                    return;
                if (u != suitor[suitor[u]])
                    INFO("Error in node ", u, ": ", suitor[u], " ", suitor[suitor[u]]);
                assert(u == suitor[suitor[u]]);
            });
        }
#endif
    }

    G->forNodes([&](node u) {
        if (M.isMatched(u))
            M.unmatch(u, M.mate(u));
    });
    G->forNodes([&](node u) {
        if (suitor[u] != none) {
            assert(u == suitor[suitor[u]]);
            M.match(u, suitor[u]);
        }
    });
}

void DynamicSuitorMatcher::findSuitorAfterEdgeInsertion(node current) {
    bool done = false;
    std::fill(inPath.begin(), inPath.end(), false);

    do {
        node partner = suitor[current];
        edgeweight heaviest = ws[current];
        inPath[current] = true;
        const count degCurrent = G->degree(current);

        if (print)
            INFO("CURRENT = ", current, " partner = ", partner, " heaviest = ", heaviest);
        bool foundNewPartner = false;
        for (index &iter = neighborIterators[current]; iter < degCurrent; ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (weight >= heaviest && !inPath[v]
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                if (print)
                    INFO("CURRENT = ", current, " found new partner ", v, " ", ws[v]);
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
            if (print)
                INFO("CURRENT = ", current, " updating partner ", partner, " Y = ", y);
            suitor[partner] = current;
            ws[partner] = heaviest;

            if (!affected[partner]) {
                if (print)
                    INFO("CURRENT = ", current, " enqueuing unaffected partner ", partner);
                if (partnerIteratorNeedsUpdate(current, partner, heaviest))
                    neighborIterators[partner] = findNeighborIndex(
                        0, neighborIterators[partner] - 1, partner, current, heaviest);
                setAffected(partner);
                inPath[partner] = true;
            } else {
                affected[current] = false;
                affected[partner] = false;
                inPath[current] = false;
                inPath[partner] = false;
                if (print)
                    INFO("partner ", partner, " was already affected, set as unaffected ", current,
                         " and ", partner);
            }

            // if the current vertex already has a suitor
            if (y != none) {
                if (print)
                    INFO("Y = ", y, " dethroned by ", current);
                affected[y] = true;
                suitor[y] = none;
                ws[y] = 0;
                current = y;
                done = false;
            } else {
                if (print)
                    INFO("Y was none");
            }
        } else {
            if (print)
                INFO("CURRENT = ", current, " no partner found!");
            affected[current] = false;
            inPath[current] = false;
        }
    } while (!done);
}

void DynamicSuitorMatcher::findSuitorAfterEdgeRemoval(node current) {
    bool done = false;
    std::fill(inPath.begin(), inPath.end(), false);

    do {
        node partner = suitor[current];
        edgeweight heaviest = ws[current];
        const count degCurrent = G->degree(current);
        if (print) {
            INFO("CURRENT = ", current, " partner = ", partner, " iterators points to ", G->outEdges[current][neighborIterators[current]]);
           INFO(neighborIterators[current], " -- ",degCurrent, " -- ", G->outEdges[current].size());
           INFO(G->outEdges[current]);
        }
        bool foundNewPartner = false;
        inPath[current] = true;

        for (index &iter = neighborIterators[current]; iter < degCurrent; ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (print)
                INFO("Analyzing neighbor ", v, ": ", inPath[v]);
            if (weight >= heaviest && !inPath[v]
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                partner = v;
                heaviest = weight;
                ++iter;
                foundNewPartner = true;
                if (print)
                    INFO("CURRENT = ", current, " found new partner ", partner);
                break;
            }
        }

        done = true;

        if (foundNewPartner) {
            assert(heaviest > ws[partner]
                   || (heaviest == ws[partner] && current < suitor[partner]));
            if (print)
                INFO("CURRENT = ", current, " y = ", suitor[partner]);
            const node y = suitor[partner];
            suitor[partner] = current;
            ws[partner] = heaviest;

            if (!affected[partner]) {
                if (partnerIteratorNeedsUpdate(current, partner, heaviest))
                    neighborIterators[partner] = findNeighborIndex(
                        0, neighborIterators[partner] - 1, partner, current, heaviest);
                setAffected(partner);
                if (print)
                    INFO("CURRENT = ", current, " enqueue affected partner ", partner);
                inPath[partner] = true;
            } else {
                affected[current] = false;
                affected[partner] = false;
                inPath[current] = false;
                inPath[partner] = false;
                if (print)
                    INFO("CURRENT = ", current, " partner already affected: ", partner);
            }

            if (y != none) {
                affected[y] = true;
                inPath[y] = true;
                suitor[y] = none;
                ws[y] = 0;
                current = y;
                done = false;
            }
        } else
            affected[current] = false;
    } while (!done);
}

void DynamicSuitorMatcher::findSuitorAfterBatchRemoval(node current) {
    bool done = false;

    do {

        node partner = suitor[current];
        edgeweight heaviest = ws[current];
        if (print)
            INFO("CURRENT = ", current, " partner = ", partner);

        for (index &iter = neighborIterators[current]; iter < G->degree(current); ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (weight >= heaviest
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                partner = v;
                if (print)
                    INFO("CURRENT = ", current, " found new partner ", partner);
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
            if (!affected[partner]) {
                if (print)
                    INFO("CURRENT = ", current, " enqueue affected partner ", partner);
                neighborIterators[partner] = findNeighborIndex(0, neighborIterators[partner] - 1,
                                                               partner, current, heaviest);
                setAffected(partner);
            } else {
                if (print)
                    INFO("CURRENT = ", current, " partner ", partner, " was already affected");
                affected[current] = false;
                affected[partner] = false;
            }
            if (print)
                INFO("CURRENT = ", current, " Y = ", y);

            // if the current vertex already has a suitor
            if (y != none) {
                affected[y] = true;
                suitor[y] = none;
                ws[y] = 0;
                current = y;
                done = false;
            }
        } else {
            affected[current] = false;
        }
    } while (!done);
}

void DynamicSuitorMatcher::doUpdate() {
#ifndef NDEBUG
    checkSortedEdges();
#endif
}

} /* namespace NetworKit */
