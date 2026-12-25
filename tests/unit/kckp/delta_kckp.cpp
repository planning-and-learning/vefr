// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "vefr/kckp/delta_kckp.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <stdexcept>
#include <urd/elements/data.hpp>
#include <urd/graph_types.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <urd/store/shape.hpp>
#include <utility>

TEST(KCKPPartitionedAdjacency, ClassifiesPartitionPairsAndRejectsInvalidTableSizes)
{
    const auto parts = urd::Sequence<size_t> { 2, 1 };
    const auto labels = urd::Sequence<std::uint32_t> { 0, 1, 2 };
    const auto matrix =
        vefr::kckp::CompatibilityMatrix(urd::graph_data<std::pair<urd::data<vefr::kckp::Vertex>, urd::data<vefr::kckp::Vertex>>> { 3, {}, parts });
    const auto layout = vefr::kckp::Graph::create(true, matrix, labels, vefr::kckp::PartPairs { 1, 2 });
    auto kinds = vefr::kckp::AdjacencyKinds(urd::row_lengths(2, 2));
    kinds[0][1] = vefr::kckp::AdjacencyKind::STATIC_ONLY;
    kinds[1][0] = vefr::kckp::AdjacencyKind::RUNTIME;
    const auto adjacency = vefr::kckp::PartitionedAdjacencyLayout(layout, kinds);

    EXPECT_TRUE(adjacency.is_implicit(0, 0));
    EXPECT_TRUE(adjacency.is_static_only(0, 1));
    EXPECT_TRUE(adjacency.is_runtime(1, 0));
    EXPECT_EQ(adjacency.row(urd::data<vefr::kckp::Vertex>(2), 1, 0), 0);

    EXPECT_THROW((vefr::kckp::PartitionedAdjacencyLayout(layout, vefr::kckp::AdjacencyKinds(urd::row_lengths(1, 2)))), std::invalid_argument);
    EXPECT_THROW((vefr::kckp::PartitionedAdjacencyLayout(layout, vefr::kckp::AdjacencyKinds(urd::row_lengths(2, 1)))), std::invalid_argument);
}
