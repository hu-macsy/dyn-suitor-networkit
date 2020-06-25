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
    suitor.resize(G.upperNodeIdBound(), none);
    ws.resize(G.upperNodeIdBound(), 0);
    neighborIterators.resize(G.upperNodeIdBound(), 0);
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

void SuitorMatcher::findSuitor(node current) {
    bool done = false;

    do {
        node partner = suitor[current];
        edgeweight heaviest = ws[current];

        for (index &iter = neighborIterators[current]; iter < G->degree(current); ++iter) {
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
                current = y;
                done = false;
            }
        }
    } while (!done);
}

void SuitorMatcher::buildMatchig() {
    G->forNodes([&](node u) {
        if (suitor[u] != none) {
        if (u != suitor[suitor[u]])
            INFO("Error in node ", u, ": ", suitor[u], " ", suitor[suitor[u]]);
            assert(u == suitor[suitor[u]]);
            M.match(u, suitor[u]);
        } else
            neighborIterators[u] = G->degree(u);
    });
}

void SuitorMatcher::run() {
#ifndef NDEBUG
    checkSortedEdges();
#endif
    G->forNodes([&](const auto u) { findSuitor(u); });
}

void SuitorMatcher::runOriginal() {
#ifndef NDEBUG
    checkSortedEdges();
#endif
    G->forNodes([&](const auto u) { findSuitorOriginal(u); });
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
                if (prevNode >= v) {
                    INFO("error, prev node ", prevNode, " vs ", v);
                    INFO(G->outEdges[u]);
                }
                assert(prevNode < v);
            }
            prev = w;
            prevNode = v;
        });
    });
}

void SuitorMatcher::sanityCheck() const {
    checkMatching();
    G->forNodes([&](const auto u) {
        if (!M.isMatched(u)) {
            if (neighborIterators[u] != G->degree(u))
                INFO("error in node ", u);
            assert(neighborIterators[u] == G->degree(u));
            assert(ws[u] == 0);
            assert(suitor[u] == none);
            G->forNeighborsOf(u, [&](const node v, const edgeweight ew) {
                assert(M.isMatched(v));
                const node mv = suitor[v];
                assert(G->weight(v, mv) > ew || (G->weight(v, mv) == ew && mv < u));
            });
        }
    });
    G->forEdges([&](const node u, const node v) { assert(M.isMatched(u) || M.isMatched(v)); });
}
#endif

} /* namespace NetworKit */
