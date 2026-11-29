// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "vefr/kckp/delta_kckp.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <span>
#include <stdexcept>
#include <urd/elements/data.hpp>
#include <urd/graph_types.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

TEST(KCKPPartitionedAdjacency, ClassifiesPartitionPairsAndRejectsInvalidTableSizes)
{
    const auto parts = urd::Store<urd::sequence<size_t>> { 2, 1 };
    const auto labels = urd::Store<urd::sequence<std::uint32_t>> { 0, 1, 2 };
    const auto matrix =
        vefr::kckp::CompatibilityMatrix(urd::graph_data<std::pair<urd::data<vefr::kckp::Vertex>, urd::data<vefr::kckp::Vertex>>> { 3, {}, parts });
    const auto layout = vefr::kckp::Graph::create(true, matrix, labels, vefr::kckp::PartPairs { 1, 2 });
    const auto kinds = std::array {
        vefr::kckp::AdjacencyKind::IMPLICIT,
        vefr::kckp::AdjacencyKind::STATIC_ONLY,
        vefr::kckp::AdjacencyKind::RUNTIME,
        vefr::kckp::AdjacencyKind::IMPLICIT,
    };
    const auto adjacency = vefr::kckp::PartitionedAdjacencyLayout(layout, kinds);

    EXPECT_TRUE(adjacency.is_implicit(0, 0));
    EXPECT_TRUE(adjacency.is_static_only(0, 1));
    EXPECT_TRUE(adjacency.is_runtime(1, 0));
    EXPECT_EQ(adjacency.row(urd::data<vefr::kckp::Vertex>(2), 1, 0), 0);

    EXPECT_THROW((vefr::kckp::PartitionedAdjacencyLayout(layout, std::span<const vefr::kckp::AdjacencyKind>(kinds).first(3))), std::invalid_argument);
}
