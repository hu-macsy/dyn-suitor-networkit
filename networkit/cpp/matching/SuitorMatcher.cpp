/*
 *  SuitorMatcher.cpp
 *
 *  Created on: 27.08.2019
 */

#include <networkit/auxiliary/Log.hpp>
#include <networkit/matching/SuitorMatcher.hpp>

namespace NetworKit {

SuitorMatcher::SuitorMatcher(const Graph &G) : Matcher(G) {
    if (G.isDirected())
        throw std::runtime_error("Matcher only defined for undirected graphs");
}

void SuitorMatcher::init() {
    // preparation of the two arrays for finding suitor
    std::fill(suitor.begin(), suitor.end(), none);
    suitor.resize(G->upperNodeIdBound(), none);
    std::fill(ws.begin(), ws.end(), 0);
    ws.resize(G->upperNodeIdBound(), 0);
    neighborIterators.clear();
    neighborIterators.resize(G->upperNodeIdBound(), 0);
    M.clear();
}

void SuitorMatcher::findSuitorOriginal(node current) {
    bool done = false;

    do {

        node partner = suitor[current];
        edgeweight heaviest = ws[current];

        G->forNeighborsOf(current, [&](const node v, const edgeweight weight) {
            if (weight > heaviest && weight > ws[v]) {
                partner = v;
                heaviest = weight;
            }
        });

        done = true;

        if (partner != none && heaviest > ws[partner]) {
            node y = suitor[partner];
            suitor[partner] = current;
            ws[partner] = heaviest;

            // if the current vertex already has a suitor
            if (y != none) {
                current = y;
                done = false;
            }
        }
    } while (!done);
}

void SuitorMatcher::findSuitor(node current, bool updateIterator) {
    bool done = false;

    bool toPrint = updateIterator;

    do {

        node partner = suitor[current];
        edgeweight heaviest = ws[current];

        for (auto &iter = neighborIterators[current]; iter < G->degree(current); ++iter) {
            const node v = G->outEdges[current][iter];
            const edgeweight weight = G->outEdgeWeights[current][iter];
            if (toPrint)
                INFO(current, " analyzing ", v);
            if (weight >= heaviest
                && (weight > ws[v] || (weight == ws[v] && current < suitor[v]))) {
                partner = v;
                heaviest = weight;
                ++iter;
                if (toPrint)
                    INFO(current, " found new partner ", partner, " with suitor ", suitor[partner]);
                break;
            }
        }

        done = true;

        if (partner != none
            && (heaviest > ws[partner] || (heaviest == ws[partner] && current < suitor[partner]))) {
            const node y = suitor[partner];
            if (toPrint)
                INFO("suitor of partner was ", y, ", updating it to ", current);
            suitor[partner] = current;
            ws[partner] = heaviest;

            // if the current vertex already has a suitor
            if (y != none) {
                if (toPrint)
                    INFO("Running recursively wth current = ", y);
                if (updateIterator && !affected[partner]) {
                    suitor[y] = none;
                    ws[y] = 0;
                    neighborIterators[partner] = findNeighborIndex(0, neighborIterators[partner] - 1, partner, current, heaviest);
                    assert(G->outEdges[partner][neighborIterators[partner]] == current);
                    setAffected(partner);
                    if (toPrint)
                        INFO("Setting ", partner, " as affected, new iterator points at ", G->outEdges[partner][neighborIterators[partner]]);
                } else
                    INFO("Not setting ", partner, " as affected because ", updateIterator, ", ", (int)affected[partner]);
                current = y;
                done = false;
            } else if (updateIterator) {
                if (toPrint)
                    INFO("Updating suitor of ", current, " because partner ", y, " was unmatched");
                neighborIterators[partner] = findNeighborIndex(0, G->degree(partner) - 1, partner, current, heaviest) + 1;
                suitor[current] = partner;
                ws[current] = heaviest;
                affected[partner] = 1;
            }
        }
    } while (!done);
}

void SuitorMatcher::matchSuitor(node u) {
    if (suitor[u] == none)
        return;

    if (suitor[u] != none && u == suitor[suitor[u]]) {
        M.match(u, suitor[u]);
    }
}

void SuitorMatcher::run() {
    init();
#ifndef NDEBUG
    checkSortedEdges();
#endif
    G->forNodes([&](const auto u) { findSuitor(u); });
    // match vertices with its suitors
    G->forNodes([&](const auto u) { matchSuitor(u); });
#ifndef NDEBUG
    checkMatching();
#endif
}

void SuitorMatcher::runOriginal() {
    init();
    G->forNodes([&](const auto u) { findSuitorOriginal(u); });
    // match vertices with its suitors
    G->forNodes([&](const auto u) { matchSuitor(u); });
#ifndef NDEBUG
    checkMatching();
#endif
}

#ifndef NDEBUG
void SuitorMatcher::checkMatching() const {
    G->forNodes([&](const auto u) {
        if (M.isMatched(u))
            return;
        G->forNeighborsOf(u, [&](const node v) {
            if (!M.isMatched(v))
                INFO("Error, ", u, " not matched and its neighbor ", v, " is not matched");
            assert(M.isMatched(v));
        });
    });
}

void SuitorMatcher::checkSortedEdges() const {
    G->forNodes([&](const auto u) {
        edgeweight prev = std::numeric_limits<edgeweight>::max();
        node prevNode = none;
        G->forNeighborsOf(u, [&](const node v, const edgeweight w) {
            assert(prev >= w);
            if (prev == w && prevNode != none) {
                if (prevNode >= v)
                    INFO("error, prev node ", prevNode, " vs ", v);
                assert(prevNode < v);
            }
            prev = w;
            prevNode = v;
        });
    });
}
#endif

} /* namespace NetworKit */
