/*
 * GraphBuilderDirectSwapGTest.cpp
 *
 *  Created on: 14.08.2014
 *      Author: Marvin Ritter (marvin.ritter@gmail.com)
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <tuple>

#include <networkit/auxiliary/Random.hpp>
#include <networkit/auxiliary/Parallel.hpp>

#include <networkit/graph/Graph.hpp>
#include <networkit/graph/GraphTools.hpp>
#include <networkit/graph/GraphBuilder.hpp>

namespace NetworKit {

class GraphBuilderDirectSwapGTest: public testing::TestWithParam< std::tuple<bool, bool> > {
public:
    virtual void SetUp();

protected:
    GraphBuilder bHouse;
    std::vector< std::pair<node, node> > houseEdgesOut;
    std::vector< std::vector<edgeweight> > Ahouse;
    count n_house;
    count m_house;

    bool isGraph() const { return !isWeighted() && !isDirected(); }
    bool isWeightedGraph() const { return isWeighted() && !isDirected(); }
    bool isDirectedGraph() const { return !isWeighted() && isDirected(); }
    bool isWeightedDirectedGraph() const { return isWeighted() && isDirected(); }

    bool isWeighted() const;
    bool isDirected() const;

    GraphBuilder createGraphBuilder(count n = 0) const;
    Graph toGraph(GraphBuilder& b) const;
};
