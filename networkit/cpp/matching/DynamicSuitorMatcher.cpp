#include <cassert>

#include <networkit/matching/DynamicSuitorMatcher.hpp>

namespace NetworKit {

void DynamicSuitorMatcher::setAffected(node u) {
    assert(!affected[u]);
    affected[u] = 1;
    affectedNodes.push_back(u);
}

bool DynamicSuitorMatcher::addEdge(const WeightedEdge &edge) {

    const auto isBetterMatch = [&](node u, node v, edgeweight ew) -> bool {
        return suitor[u] == none || (ws[u] < ew || (ws[u] == ew && v < suitor[u]));
    };

    // TODO The first two checks are not needed if we have single edge insertions
    if (!affected[edge.u] && !affected[edge.v] && isBetterMatch(edge.u, edge.v, edge.weight)
        && isBetterMatch(edge.v, edge.u, edge.weight)) {
        setAffected(edge.u);
        setAffected(edge.v);
        return true;
    }

    return false;
}

void DynamicSuitorMatcher::addBatch(const std::vector<WeightedEdge> &edges) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    INFO("Adding batch of ", edges.size(), " edges.");
    const auto isBetterMatch = [&](node u, node v, edgeweight ew) -> bool {
        return suitor[u] == none || (ws[u] < ew || (ws[u] == ew && v < suitor[u]));
    };

    for (const auto &edge : edges) {
        INFO("Handling edge ", edge.u, " ", edge.v);
        for (node x : {edge.u, edge.v})
            INFO("suitor[", x, "] = ", suitor[x], ", points to ",
                 neighborIterators[x] < G->degree(x) ? G->outEdges[x][neighborIterators[x]] : none);
        if (!isBetterMatch(edge.u, edge.v, edge.weight)
            || !isBetterMatch(edge.v, edge.u, edge.weight)) {
            INFO("Skipping edge");
            continue;
        }

        assert(affectedNodes.empty());
        neighborIterators[edge.u] =
            findNeighborIndex(0, neighborIterators[edge.u] - 1, edge.u, edge.v, 1);
        affected[edge.u] = 1;
        affectedNodes.push_back(edge.u);
        do {
            const node top = affectedNodes.back();
            affectedNodes.pop_back();
            findSuitorAfterBatchUpdate(top);
        } while (!affectedNodes.empty());

        std::fill(affected.begin(), affected.end(), 0);
        G->forNodes([&](node u) {
            if (suitor[u] == none)
                return;
            if (u != suitor[suitor[u]])
                INFO("Error in node ", u, ": ", suitor[u], " ", suitor[suitor[u]]);
            assert(u == suitor[suitor[u]]);
        });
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

void DynamicSuitorMatcher::removeBatch(const std::vector<Edge> &edges) {
#ifndef NDEBUG
    checkSortedEdges();
#endif

    for (const auto &edge : edges) {
        if (suitor[edge.u] == edge.v) {
            INFO("Handling edge ", edge.u, " ", edge.v);
            affectedNodes.clear();
            std::fill(affected.begin(), affected.end(), 0);

            setAffected(edge.u);
            setAffected(edge.v);
            suitor[edge.u] = suitor[edge.v] = none;
            ws[edge.u] = ws[edge.v] = 0;
            neighborIterators[edge.u] = neighborIterators[edge.v] = 0;
            do {
                node top = affectedNodes.back();
                affectedNodes.pop_back();
                findSuitorAfterBatchRemoval(top);
            } while (!affectedNodes.empty());

            G->forNodes([&](node u) {
                if (suitor[u] == none)
                    return;
                if (u != suitor[suitor[u]])
                    INFO("Error in node ", u, ": ", suitor[u], " ", suitor[suitor[u]]);
                assert(u == suitor[suitor[u]]);
            });
        }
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

bool DynamicSuitorMatcher::removeEdge(node u, node v) {
    if (suitor[u] == v) {
        setAffected(u);
        setAffected(v);
        suitor[u] = suitor[v] = none;
        ws[u] = ws[v] = 0;
        return true;
    }
    return false;
}

void DynamicSuitorMatcher::findSuitorAfterBatchUpdate(node current) {
    static bool print = true;
    bool done = false;

    std::vector<bool> inPath(G->upperNodeIdBound(), false);
    do {

        node partner = suitor[current];
        edgeweight heaviest = ws[current];
        inPath[current] = true;

        if (print)
            INFO("CURRENT = ", current, " partner = ", partner, " heaviest = ", heaviest);
        for (index &iter = neighborIterators[current]; iter < G->degree(current); ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (weight >= heaviest && !inPath[v]
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                if (print)
                    INFO("CURRENT = ", current, " found new partner ", v, " ", ws[v]);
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
            if (print)
                INFO("CURRENT = ", current, " updating partner ", partner, " Y = ", y);
            suitor[partner] = current;
            ws[partner] = heaviest;

            if (!affected[partner]) {
                if (print)
                    INFO("CURRENT = ", current, " enqueuing unaffected partner ", partner);
                if (neighborIterators[partner] >= G->degree(partner)
                    || G->outEdges[partner][neighborIterators[partner]] > current)
                    neighborIterators[partner] = findNeighborIndex(
                        0, neighborIterators[partner] - 1, partner, current, heaviest);
                affected[partner] = 1;
                affectedNodes.push_back(partner);
                inPath[partner] = true;
            } else {
                affected[current] = 0;
                inPath[current] = false;
                affected[partner] = 0;
                inPath[partner] = false;
                if (print)
                    INFO("partner ", partner, " was already affected, set as unaffected ", current,
                         " and ", partner);
            }

            // if the current vertex already has a suitor
            if (y != none) {
                if (print)
                    INFO("Y = ", y, " dethroned by ", current);
                affected[y] = 1;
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
            affected[current] = 0;
            inPath[current] = false;
        }
    } while (!done);
}

void DynamicSuitorMatcher::findSuitorAfterBatchRemoval(node current) {
    bool done = false;
    do {

        node partner = suitor[current];
        edgeweight heaviest = ws[current];
        INFO("CURRENT = ", current, " partner = ", partner);

        for (index &iter = neighborIterators[current]; iter < G->degree(current); ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (weight >= heaviest
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                partner = v;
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
                INFO("CURRENT = ", current, " enqueue affected partner ", partner);
                neighborIterators[partner] = findNeighborIndex(0, neighborIterators[partner] - 1,
                                                               partner, current, heaviest);
                setAffected(partner);
            } else {
                INFO("CURRENT = ", current, " partner ", partner, " was already affected");
                affected[current] = 0;
                affected[partner] = 0;
            }
            INFO("CURRENT = ", current, " Y = ", y);

            // if the current vertex already has a suitor
            if (y != none) {
                affected[y] = 1;
                suitor[y] = none;
                ws[y] = 0;
                current = y;
                done = false;
            }
        } else
            affected[current] = 0;
    } while (!done);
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
                    neighborIterators[partner] = findNeighborIndex(
                        0, neighborIterators[partner] - 1, partner, current, heaviest);
                    setAffected(partner);
                }
                suitor[y] = none;
                ws[y] = 0;
                current = y;
                done = false;
            } else {
                suitor[current] = partner;
                ws[current] = heaviest;
                if (!affected[partner]) {
                    affected[partner] = 1;
                    affectedNotInQueue.push_back(partner);
                }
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
#ifndef NDEBUG
    checkMatching();
#endif
}

} /* namespace NetworKit */
