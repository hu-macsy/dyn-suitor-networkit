/*
 * MatcherGTest.cpp
 *
 *  Created on: Feb 7, 2013
 *      Author: Henning
 */

#include <gtest/gtest.h>

#include <networkit/auxiliary/Random.hpp>
#include <networkit/generators/ErdosRenyiGenerator.hpp>
#include <networkit/graph/Graph.hpp>
#include <networkit/graph/GraphTools.hpp>
#include <networkit/io/DibapGraphReader.hpp>
#include <networkit/io/METISGraphReader.hpp>
#include <networkit/io/NetworkitBinaryReader.hpp>
#include <networkit/matching/DynamicSuitorMatcher.hpp>
#include <networkit/matching/LocalMaxMatcher.hpp>
#include <networkit/matching/Matcher.hpp>
#include <networkit/matching/Matching.hpp>
#include <networkit/matching/PathGrowingMatcher.hpp>
#include <networkit/matching/SuitorMatcher.hpp>

namespace NetworKit {

class MatcherGTest : public testing::Test {};

TEST_F(MatcherGTest, testSuitorMatcherUnweighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1001, 0.01, false).generate();
        G = GraphTools::toWeighted(G);
        G.removeSelfLoops();
        G.removeMultiEdges();
        G.sortOutEdgesByWeight();
        SuitorMatcher sm(G);
        sm.run();
        sm.buildMatchig();
        const auto m = sm.getMatching().weight(G);
        INFO("Weight = ", m);
        sm.sanityCheck();
        SuitorMatcher sm2(G);
        sm2.runOriginal();
        sm2.buildMatchig();
        const auto m2 = sm2.getMatching().weight(G);
        INFO("Weight = ", m2);
        assert(m == m2);
    }
}

TEST_F(MatcherGTest, testSuitorMatcherWeighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1001, 0.01, false).generate();
        G.removeSelfLoops();
        G.removeMultiEdges();
        G = GraphTools::toWeighted(G);
        G.forEdges([&](node u, node v) { G.setWeight(u, v, Aux::Random::probability()); });
        G.sortOutEdgesByWeight();
        SuitorMatcher sm(G);
        sm.run();
        sm.buildMatchig();
        const auto m = sm.getMatching().weight(G);
        INFO("Weight = ", m);
        sm.sanityCheck();
        SuitorMatcher sm2(G);
        sm2.runOriginal();
        sm2.buildMatchig();
        const auto m2 = sm2.getMatching().weight(G);
        INFO("Weight = ", m2);
        assert(m == m2);
    }
}

TEST_F(MatcherGTest, testDynSuitorSingleInsertionUnweighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1001, 0.01, false).generate();
        G = GraphTools::toWeighted(G);
        G.sortOutEdgesByWeight();

        for (int i = 0; i < 1000; ++i) {
            DynamicSuitorMatcher dyn(G);
            dyn.run();

            node u, v;
            do {
                u = GraphTools::randomNode(G);
                v = GraphTools::randomNode(G);
            } while (u == v || G.hasEdge(u, v));

            G.addEdge(u, v);
            G.updateAdjlistAfterEdgeAddition(u, v, dyn.neighborIterators);
            dyn.addEdge(WeightedEdge(u, v, 1));
            dyn.buildMatchig();
            const double dynW = dyn.getMatching().weight(G);
            dyn.sanityCheck();
            SuitorMatcher sm(G);
            sm.run();
            sm.buildMatchig();
            const double ms = sm.getMatching().weight(G);
            assert(dynW == ms);
            if (i % 100 == 0)
                INFO("done ", i);
        }
    }
}

TEST_F(MatcherGTest, testDynSuitorSingleInsertionWeighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1001, 0.01, false).generate();
        G = GraphTools::toWeighted(G);
        G.forEdges([&G](node u, node v) { G.setWeight(u, v, Aux::Random::probability()); });
        G.sortOutEdgesByWeight();

        for (int i = 0; i < 1000; ++i) {
            DynamicSuitorMatcher dyn(G);
            dyn.run();

            node u, v;
            do {
                u = GraphTools::randomNode(G);
                v = GraphTools::randomNode(G);
            } while (u == v || G.hasEdge(u, v));

            G.addEdge(u, v);
            G.updateAdjlistAfterEdgeAddition(u, v, dyn.neighborIterators);
            dyn.addEdge(WeightedEdge(u, v, 1));
            dyn.buildMatchig();
            const double dynW = dyn.getMatching().weight(G);
            dyn.sanityCheck();
            SuitorMatcher sm(G);
            sm.run();
            sm.buildMatchig();
            const double ms = sm.getMatching().weight(G);
            assert(dynW == ms);
            if (i % 100 == 0)
                INFO("done ", i);
        }
    }
}

TEST_F(MatcherGTest, testDynSuitorSingleRemUnweighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1001, 0.05, false).generate();
        G = GraphTools::toWeighted(G);
        G.sortOutEdgesByWeight();

        for (int i = 0; i < 500; ++i) {
            DynamicSuitorMatcher dyn(G);
            dyn.run();
            const auto [u, v] = GraphTools::randomEdge(G, true);
            G.updateAdjlistAfterEdgeRemoval(u, v, G.weight(u, v), dyn.neighborIterators);
            bool didUpdate = dyn.removeEdge(u, v);
            dyn.buildMatchig();
            dyn.sanityCheck();

            SuitorMatcher sm(G);
            sm.run();
            sm.buildMatchig();
            assert(dyn.getMatching().weight(G) >= sm.getMatching().weight(G));
            if (i % 100 == 0)
                INFO("Done ", i);
        }
    }
}

TEST_F(MatcherGTest, testDynSuitorSingleRemWeighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1001, 0.05, false).generate();
        G = GraphTools::toWeighted(G);
        G.forEdges([&G](node u, node v) { G.setWeight(u, v, Aux::Random::probability()); });
        G.sortOutEdgesByWeight();

        for (int i = 0; i < 500; ++i) {
            DynamicSuitorMatcher dyn(G);
            dyn.run();
            const auto [u, v] = GraphTools::randomEdge(G, true);
            G.updateAdjlistAfterEdgeRemoval(u, v, G.weight(u, v), dyn.neighborIterators);
            INFO("Handling edge ", u, ", ", v);
            bool didUpdate = dyn.removeEdge(u, v);
            dyn.buildMatchig();
            dyn.sanityCheck();

            SuitorMatcher sm(G);
            sm.run();
            sm.buildMatchig();
            INFO("Dyn weight = ", dyn.getMatching().weight(G),
                 " static weight = ", sm.getMatching().weight(G));
        }
    }
}

TEST_F(MatcherGTest, testDynSuitorBatchInsUnweighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1000, 0.05, false).generate();
        G = GraphTools::toWeighted(G);

        std::vector<WeightedEdge> wEdges;
        std::vector<count> additionsPerNode(G.upperNodeIdBound());
        std::vector<node> affectedNodes;

        const auto updateNode = [&](node u) {
            if (additionsPerNode[u] == 0)
                affectedNodes.push_back(u);
            ++additionsPerNode[u];
        };

        for (int i = 0; i < 1000; ++i) {
            const auto [u, v] = GraphTools::randomEdge(G, true);
            assert(G.hasEdge(u, v));
            wEdges.emplace_back(u, v, 1);
            G.removeEdge(u, v);
            updateNode(u);
            updateNode(v);
        }

        G.sortOutEdgesByWeight();
        DynamicSuitorMatcher dm(G);
        dm.run();
        std::vector<count> additions;
        for (node u : affectedNodes)
            additions.push_back(additionsPerNode[u]);

        for (auto &edge : wEdges)
            G.addEdge(edge.u, edge.v, edge.weight);
        G.processBatchAdditions(affectedNodes, additions, dm.affected, dm.neighborIterators);
        dm.addBatch(wEdges);
        dm.buildMatchig();
        dm.sanityCheck();

        INFO("DYN: ", dm.getMatching().weight(G));
        SuitorMatcher sm(G);
        sm.run();
        sm.buildMatchig();
        INFO("Static: ", sm.getMatching().weight(G));
    }
}

TEST_F(MatcherGTest, testDynSuitorBatchInsWeighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1000, 0.05, false).generate();
        G = GraphTools::toWeighted(G);
        G.forEdges([&G](node u, node v) { G.setWeight(u, v, Aux::Random::probability()); });

        std::vector<WeightedEdge> wEdges;
        std::vector<count> additionsPerNode(G.upperNodeIdBound());
        std::vector<node> affectedNodes;

        const auto updateNode = [&](node u) {
            if (additionsPerNode[u] == 0)
                affectedNodes.push_back(u);
            ++additionsPerNode[u];
        };

        for (int i = 0; i < 1000; ++i) {
            const auto [u, v] = GraphTools::randomEdge(G);
            assert(G.hasEdge(u, v));
            wEdges.emplace_back(u, v, G.weight(u, v));
            G.removeEdge(u, v);
            updateNode(u);
            updateNode(v);
        }

        G.sortOutEdgesByWeight();
        DynamicSuitorMatcher dm(G);
        dm.run();

        std::vector<count> additions;
        for (node u : affectedNodes)
            additions.push_back(additionsPerNode[u]);

        for (auto &edge : wEdges)
            G.addEdge(edge.u, edge.v, edge.weight);
        G.processBatchAdditions(affectedNodes, additions, dm.affected, dm.neighborIterators);
        dm.addBatch(wEdges);
        dm.buildMatchig();
        dm.sanityCheck();

        INFO("DYN: ", dm.getMatching().weight(G));
        SuitorMatcher sm(G);
        sm.run();
        sm.buildMatchig();
        INFO("Static: ", sm.getMatching().weight(G));
    }
}

TEST_F(MatcherGTest, testDynSuitorBatchRemUnweighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1000, 0.1, false).generate();
        G = GraphTools::toWeighted(G);

        G.sortOutEdgesByWeight();
        DynamicSuitorMatcher dm(G);
        dm.run();

        const count nRemovals = 2000;
        std::vector<Edge> edges;
        std::unordered_set<Edge> removals;
        std::vector<index> heaviestRemovals(G.upperNodeIdBound(), none);
        std::vector<node> affectedNodes;
        for (int i = 0; i < nRemovals; ++i) {
            node u, v;
            do {
                std::tie(u, v) = GraphTools::randomEdge(G);
                if (u > v)
                    std::swap(u, v);
            } while (u == none || v == none || removals.find(Edge(u, v)) != removals.end());

            edges.emplace_back(u, v);

            auto updateHR = [&](node x, node y) {
                index idx = 0;
                for (node neighbor : G.neighborRange(x)) {
                    if (neighbor == y)
                        break;
                    ++idx;
                }
                if (heaviestRemovals[x] == none)
                    affectedNodes.push_back(x);
                heaviestRemovals[x] = std::min(heaviestRemovals[x], idx);
                G.outEdges[x][idx] = none;

                for (int i = 0; i < heaviestRemovals[x]; ++i)
                    assert(G.outEdges[x][i] != none);
            };

            updateHR(u, v);
            updateHR(v, u);
        }

        G.processBatchRemovals(affectedNodes, heaviestRemovals, nRemovals, dm.neighborIterators);
        dm.removeBatch(edges);
        dm.buildMatchig();
        dm.sanityCheck();

        SuitorMatcher sm(G);
        sm.run();
        sm.buildMatchig();

        const double dmw = dm.getMatching().weight(G), smw = sm.getMatching().weight(G);
        INFO("DYN: ", dmw);
        INFO("Static: ", smw);
        assert(dmw == smw);
    }
}

TEST_F(MatcherGTest, testDynSuitorBatchRemWeighted) {
    for (int seed : {1, 2, 3, 4, 5}) {
        Aux::Random::setSeed(seed, false);
        auto G = ErdosRenyiGenerator(1000, 0.1, false).generate();
        G = GraphTools::toWeighted(G);
        G.forEdges([&G](node u, node v) { G.setWeight(u, v, Aux::Random::probability()); });

        G.sortOutEdgesByWeight();
        DynamicSuitorMatcher dm(G);
        dm.run();

        const count nRemovals = 2000;
        std::vector<Edge> edges;
        std::unordered_set<Edge> removals;
        std::vector<index> heaviestRemovals(G.upperNodeIdBound(), none);
        std::vector<node> affectedNodes;
        for (int i = 0; i < nRemovals; ++i) {
            node u, v;
            do {
                std::tie(u, v) = GraphTools::randomEdge(G);
                if (u > v)
                    std::swap(u, v);
            } while (u == none || v == none || removals.find(Edge(u, v)) != removals.end());

            edges.emplace_back(u, v);

            auto updateHR = [&](node x, node y) {
                index idx = 0;
                for (node neighbor : G.neighborRange(x)) {
                    if (neighbor == y)
                        break;
                    ++idx;
                }
                if (heaviestRemovals[x] == none)
                    affectedNodes.push_back(x);
                heaviestRemovals[x] = std::min(heaviestRemovals[x], idx);
                G.outEdges[x][idx] = none;

                for (int i = 0; i < heaviestRemovals[x]; ++i)
                    assert(G.outEdges[x][i] != none);
            };

            updateHR(u, v);
            updateHR(v, u);
        }

        G.processBatchRemovals(affectedNodes, heaviestRemovals, nRemovals, dm.neighborIterators);
        dm.removeBatch(edges);
        dm.buildMatchig();
        dm.sanityCheck();

        SuitorMatcher sm(G);
        sm.run();
        sm.buildMatchig();

        const double dmw = dm.getMatching().weight(G), smw = sm.getMatching().weight(G);
        INFO("DYN: ", dmw);
        INFO("Static: ", smw);
        assert(dmw == smw);
    }
}

TEST_F(MatcherGTest, testLocalMaxMatching) {
    count n = 50;
    Graph G(n);
    G.forNodePairs([&](node u, node v) { G.addEdge(u, v); });

    LocalMaxMatcher localMaxMatcher(G);

    TRACE("Start localMax matching");
    localMaxMatcher.run();
    Matching M = localMaxMatcher.getMatching();
    TRACE("Finished localMax matching");

    count numExpEdges = n / 2;
    bool isProper = M.isProper(G);
    EXPECT_TRUE(isProper);
    EXPECT_EQ(M.size(G), numExpEdges);

#if !defined _WIN32 && !defined _WIN64 && !defined WIN32 && !defined WIN64
    DibapGraphReader reader;
    Graph airfoil1 = reader.read("input/airfoil1.gi");
    LocalMaxMatcher lmm(airfoil1);
    lmm.run();
    M = lmm.getMatching();
    isProper = M.isProper(airfoil1);
    EXPECT_TRUE(isProper);
    DEBUG("LocalMax on airfoil1 produces matching of size: ", M.size(G));
#endif
}

TEST_F(MatcherGTest, testLocalMaxMatchingDirectedWarning) {
    Graph G(2, false, true);
    G.addEdge(0, 1);
    EXPECT_THROW(LocalMaxMatcher localMaxMatcher(G), std::runtime_error);
}

TEST_F(MatcherGTest, testPgaMatchingOnWeightedGraph) {
    count n = 50;
    Graph G(n);
    G.forNodePairs([&](node u, node v) { G.addEdge(u, v, Aux::Random::real()); });
    PathGrowingMatcher pgaMatcher(G);
    EXPECT_NO_THROW(pgaMatcher.run());
}

TEST_F(MatcherGTest, testPgaMatchingWithSelfLoops) {
    count n = 50;
    Graph G(n);
    G.forNodePairs([&](node u, node v) { G.addEdge(u, v, Aux::Random::real()); });
    G.forNodes([&](node u) { G.addEdge(u, u); });
    EXPECT_THROW(PathGrowingMatcher pgaMatcher(G), std::invalid_argument);
}

TEST_F(MatcherGTest, testPgaMatching) {
    count n = 50;
    Graph G(n);
    G.forNodePairs([&](node u, node v) { G.addEdge(u, v); });
    PathGrowingMatcher pgaMatcher(G);

    DEBUG("Start PGA matching on 50-clique");

    pgaMatcher.run();
    Matching M = pgaMatcher.getMatching();

    count numExpEdges = n / 2;
    bool isProper = M.isProper(G);
    EXPECT_TRUE(isProper);
    EXPECT_EQ(M.size(G), numExpEdges);
    DEBUG("Finished PGA matching on 50-clique");

#if !defined _WIN32 && !defined _WIN64 && !defined WIN32 && !defined WIN64
    DibapGraphReader reader;
    Graph airfoil1 = reader.read("input/airfoil1.gi");
    PathGrowingMatcher pga2(airfoil1);
    pga2.run();
    M = pga2.getMatching();
    isProper = M.isProper(airfoil1);
    EXPECT_TRUE(isProper);
    DEBUG("PGA on airfoil1 produces matching of size: ", M.size(G));
#endif
}

TEST_F(MatcherGTest, debugValidMatching) {
    METISGraphReader reader;
    Graph G = reader.read("coAuthorsDBLP.graph");

    LocalMaxMatcher pmatcher(G);
    pmatcher.run();
    Matching M = pmatcher.getMatching();

    bool isProper = M.isProper(G);
    EXPECT_TRUE(isProper);
}

} // namespace NetworKit
