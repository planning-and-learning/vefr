// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "vefr/kckp/kckp.hpp"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>
#include <span>
#include <urd/elements/data.hpp>
#include <urd/graph_types.hpp>
#include <urd/kinds.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/store.hpp>
#include <utility>

namespace
{
using Extension = urd::Store<urd::sequence<std::uint32_t>>;
using Extensions = urd::Store<urd::sequence<Extension>>;
/// The labels of a part's vertices, and those of every part.
using Domain = urd::Store<urd::sequence<std::uint32_t>>;
using Domains = urd::Store<urd::sequence<Domain>>;

class LabeledGraph
{
public:
    explicit LabeledGraph(vefr::kckp::Graph graph) : m_graph(std::move(graph)), m_domains(m_graph.num_parts())
    {
        for (std::uint32_t partition = 0; partition < m_graph.num_parts(); ++partition)
            for (const auto vertex : m_graph.part(partition))
                m_domains[partition].push_back(get_object(vertex));
    }

    [[nodiscard]] const vefr::kckp::Graph& get_graph() const noexcept { return m_graph; }

    [[nodiscard]] bool is_satisfiable() const noexcept { return m_graph.is_satisfiable(); }

    [[nodiscard]] const Domains& get_domains() const noexcept { return m_domains; }

    [[nodiscard]] std::uint32_t get_object(urd::data<vefr::kckp::Vertex> vertex) const noexcept { return m_graph.label(vertex); }

    [[nodiscard]] urd::data<vefr::kckp::Vertex> find_vertex(std::uint32_t partition, std::uint32_t object) const
    {
        if (partition >= m_graph.num_parts())
            return {};
        for (const auto vertex : m_graph.part(partition))
            if (get_object(vertex) == object)
                return vertex;
        return {};
    }

private:
    vefr::kckp::Graph m_graph;
    Domains m_domains;
};

template<typename BinaryCompatible>
LabeledGraph make_graph(Domains domains, bool satisfiable, BinaryCompatible binary_compatible)
{
    auto partition_sizes = urd::Store<urd::sequence<size_t>> {};
    auto vertex_labels = urd::Store<urd::sequence<std::uint32_t>> {};
    partition_sizes.reserve(domains.size());
    for (const auto& variable_domain : domains)
    {
        partition_sizes.push_back(variable_domain.size());
        for (const auto object : variable_domain)
            vertex_labels.push_back(object);
    }

    const auto num_partitions = static_cast<std::uint32_t>(domains.size());
    auto adjacency = vefr::kckp::CompatibilityMatrix(
        urd::graph_data<std::pair<urd::data<vefr::kckp::Vertex>, urd::data<vefr::kckp::Vertex>>> { vertex_labels.size(), {}, partition_sizes });
    auto first_vertex_of = urd::Store<urd::sequence<std::uint32_t>>(num_partitions + 1, 0);
    for (std::uint32_t partition = 0; partition < num_partitions; ++partition)
        first_vertex_of[partition + 1] = first_vertex_of[partition] + static_cast<std::uint32_t>(partition_sizes[partition]);
    auto universal_partition_pairs = vefr::kckp::PartPairs {};

    for (std::uint32_t first_partition = 0; first_partition < num_partitions; ++first_partition)
        for (std::uint32_t second_partition = first_partition + 1; second_partition < num_partitions; ++second_partition)
        {
            auto universal = true;
            for (std::uint32_t first_bit = 0; first_bit < partition_sizes[first_partition]; ++first_bit)
                for (std::uint32_t second_bit = 0; second_bit < partition_sizes[second_partition]; ++second_bit)
                {
                    if (!binary_compatible(first_partition, domains[first_partition][first_bit], second_partition, domains[second_partition][second_bit]))
                    {
                        universal = false;
                        continue;
                    }

                    adjacency.add_edge(urd::data<vefr::kckp::Vertex>(first_vertex_of[first_partition] + first_bit),
                                       urd::data<vefr::kckp::Vertex>(first_vertex_of[second_partition] + second_bit));
                }

            if (universal)
            {
                universal_partition_pairs.insert(static_cast<size_t>(first_partition) * num_partitions + second_partition);
                universal_partition_pairs.insert(static_cast<size_t>(second_partition) * num_partitions + first_partition);
            }
        }

    return LabeledGraph(vefr::kckp::Graph::create(satisfiable, adjacency, vertex_labels, universal_partition_pairs));
}

Extensions enumerate(const LabeledGraph& graph, std::initializer_list<std::uint32_t> prefix_values, vefr::kckp::Workspace& workspace)
{
    auto prefix = urd::Store<urd::sequence<urd::data<vefr::kckp::Vertex>>> {};
    auto partition = std::uint32_t { 0 };
    for (const auto value : prefix_values)
        prefix.push_back(graph.find_vertex(partition++, value));

    auto result = Extensions {};
    vefr::kckp::KCKP(graph.get_graph())
        .for_each_compatible_extension(std::span<const urd::data<vefr::kckp::Vertex>>(prefix),
                                       workspace,
                                       [&](std::span<const urd::data<vefr::kckp::Vertex>> extension)
                                       {
                                           auto values = Extension {};
                                           for (const auto vertex : extension)
                                               values.push_back(graph.get_object(vertex));
                                           result.push_back(std::move(values));
                                       });
    return result;
}

Extensions enumerate_cliques(const LabeledGraph& graph, vefr::kckp::Workspace& workspace)
{
    auto result = Extensions {};
    vefr::kckp::KCKP(graph.get_graph())
        .for_each_clique(
            [&](const auto& clique)
            {
                auto values = Extension {};
                for (const auto vertex : clique)
                    values.push_back(graph.get_object(vertex));
                result.push_back(std::move(values));
            },
            workspace);
    return result;
}
}

TEST(KCKP, PlainCliqueEnumerationReturnsFullAssignments)
{
    const auto graph =
        make_graph(Domains { { 0, 1 }, { 2, 3 } }, true, [](auto, std::uint32_t first, auto, std::uint32_t second) { return second == first + 2; });

    auto workspace = vefr::kckp::Workspace {};
    EXPECT_EQ(enumerate_cliques(graph, workspace), (Extensions { { 0, 2 }, { 1, 3 } }));
}

TEST(KCKP, ValidatesVertexPrefixes)
{
    const auto graph =
        make_graph(Domains { { 0, 1 }, { 2, 3 } }, true, [](auto, std::uint32_t first, auto, std::uint32_t second) { return second == first + 2; });
    const auto& raw_graph = graph.get_graph();
    auto workspace = vefr::kckp::Workspace {};
    const auto count_extensions = [&](std::initializer_list<urd::data<vefr::kckp::Vertex>> prefix)
    {
        auto count = size_t { 0 };
        vefr::kckp::KCKP(raw_graph).for_each_compatible_extension(std::span<const urd::data<vefr::kckp::Vertex>>(prefix.begin(), prefix.size()),
                                                                  workspace,
                                                                  [&](std::span<const urd::data<vefr::kckp::Vertex>>) { ++count; });
        return count;
    };

    EXPECT_EQ(count_extensions({ graph.find_vertex(0, 0) }), 1);
    EXPECT_EQ(count_extensions({ graph.find_vertex(1, 2) }), 0);
    EXPECT_EQ(count_extensions({ urd::data<vefr::kckp::Vertex>(static_cast<std::uint32_t>(raw_graph.num_vertices())) }), 0);
    EXPECT_EQ(count_extensions({ graph.find_vertex(0, 0), graph.find_vertex(1, 3) }), 0);
}

TEST(KCKPGraph, ArcConsistencyAndSeededEnumerationCoverDegenerateCases)
{
    const auto graph = make_graph(Domains { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7 } },
                                  true,
                                  [](std::uint32_t first_partition, std::uint32_t first, std::uint32_t second_partition, std::uint32_t second)
                                  {
                                      const auto lhs = first;
                                      const auto rhs = second;
                                      if (first_partition == 0 && second_partition == 1)
                                          return (lhs == 0 && (rhs == 3 || rhs == 4)) || (lhs == 1 && rhs == 4) || (lhs == 2 && rhs == 5);
                                      if (first_partition == 1 && second_partition == 2)
                                          return (lhs == 3 && rhs == 6) || (lhs == 4 && (rhs == 6 || rhs == 7));
                                      return true;
                                  });

    ASSERT_TRUE(graph.is_satisfiable());
    EXPECT_EQ(graph.get_domains()[0], (Domain { 0, 1 }));
    EXPECT_EQ(graph.get_domains()[1], (Domain { 3, 4 }));
    EXPECT_EQ(graph.get_domains()[2], (Domain { 6, 7 }));

    auto workspace = vefr::kckp::Workspace {};
    const auto all = Extensions { { 0, 3, 6 }, { 0, 4, 6 }, { 0, 4, 7 }, { 1, 4, 6 }, { 1, 4, 7 } };
    EXPECT_EQ(enumerate(graph, {}, workspace), all);
    EXPECT_EQ(enumerate(graph, { 0 }, workspace), (Extensions { { 3, 6 }, { 4, 6 }, { 4, 7 } }));
    EXPECT_TRUE(enumerate(graph, { 2 }, workspace).empty());
    EXPECT_TRUE(enumerate(graph, { 1, 3 }, workspace).empty());

    EXPECT_EQ(enumerate(graph, { 0, 3, 6 }, workspace), (Extensions { {} }));
    EXPECT_TRUE(enumerate(graph, { 1, 3, 6 }, workspace).empty());

    const auto unary = make_graph(Domains { { 9 } }, true, [](auto, auto, auto, auto) { return true; });
    EXPECT_EQ(enumerate(unary, {}, workspace), (Extensions { { 9 } }));
    EXPECT_EQ(enumerate(graph, {}, workspace), all);

    const auto satisfiable_nullary = make_graph(Domains {}, true, [](auto, auto, auto, auto) { return true; });
    const auto dead_nullary = make_graph(Domains {}, false, [](auto, auto, auto, auto) { return true; });
    EXPECT_EQ(enumerate(satisfiable_nullary, {}, workspace), (Extensions { {} }));
    EXPECT_TRUE(enumerate(dead_nullary, {}, workspace).empty());

    const auto dead_unary = make_graph(Domains { { 8, 9 } }, false, [](auto, auto, auto, auto) { return true; });
    EXPECT_TRUE(dead_unary.get_domains()[0].empty());
}

TEST(KCKPGraph, IncrementalSupportsPropagateAsymmetricCascadeAndPreserveCompactionOrder)
{
    const auto graph = make_graph(Domains { { 3, 1, 2, 0 }, { 11, 10 }, { 22, 20, 21 }, { 30 } },
                                  true,
                                  [](std::uint32_t first_partition, std::uint32_t first, std::uint32_t second_partition, std::uint32_t second)
                                  {
                                      const auto lhs = first;
                                      const auto rhs = second;
                                      if (first_partition == 0 && second_partition == 1)
                                          return (rhs == 10 && (lhs == 1 || lhs == 0)) || (rhs == 11 && (lhs == 3 || lhs == 2));
                                      if (first_partition == 1 && second_partition == 2)
                                          return (lhs == 10 && (rhs == 20 || rhs == 21)) || (lhs == 11 && (rhs == 21 || rhs == 22));
                                      if (first_partition == 2 && second_partition == 3)
                                          return lhs == 20 && rhs == 30;
                                      return true;
                                  });

    ASSERT_TRUE(graph.is_satisfiable());
    EXPECT_EQ(graph.get_domains()[0], (Domain { 1, 0 }));
    EXPECT_EQ(graph.get_domains()[1], (Domain { 10 }));
    EXPECT_EQ(graph.get_domains()[2], (Domain { 20 }));
    EXPECT_EQ(graph.get_domains()[3], (Domain { 30 }));

    auto workspace = vefr::kckp::Workspace {};
    EXPECT_EQ(enumerate(graph, {}, workspace), (Extensions { { 1, 10, 20, 30 }, { 0, 10, 20, 30 } }));
}

TEST(KCKPGraph, EmptyPartitionMakesGraphUnsatisfiable)
{
    const auto graph = make_graph(Domains { { 0, 1 }, {}, { 2 } }, true, [](auto, auto, auto, auto) { return true; });

    EXPECT_FALSE(graph.is_satisfiable());
    for (const auto& variable_domain : graph.get_domains())
        EXPECT_TRUE(variable_domain.empty());

    auto workspace = vefr::kckp::Workspace {};
    EXPECT_TRUE(enumerate(graph, {}, workspace).empty());
}

TEST(KCKPGraph, ArcConsistencyDoesNotImplyClique)
{
    const auto graph = make_graph(Domains { { 0, 1 }, { 2, 3 }, { 4, 5 } },
                                  true,
                                  [](std::uint32_t first_partition, std::uint32_t first, std::uint32_t second_partition, std::uint32_t second)
                                  {
                                      const auto lhs = first;
                                      const auto rhs = second;
                                      if (first_partition == 0 && second_partition == 1)
                                          return (lhs == 0 && rhs == 2) || (lhs == 1 && rhs == 3);
                                      if (first_partition == 1 && second_partition == 2)
                                          return (lhs == 2 && rhs == 4) || (lhs == 3 && rhs == 5);
                                      return (lhs == 0 && rhs == 5) || (lhs == 1 && rhs == 4);
                                  });

    ASSERT_TRUE(graph.is_satisfiable());
    EXPECT_EQ(graph.get_domains()[0], (Domain { 0, 1 }));
    EXPECT_EQ(graph.get_domains()[1], (Domain { 2, 3 }));
    EXPECT_EQ(graph.get_domains()[2], (Domain { 4, 5 }));

    auto workspace = vefr::kckp::Workspace {};
    EXPECT_TRUE(enumerate(graph, {}, workspace).empty());
}

TEST(KCKPGraph, SupportAcrossBitsetBlockBoundaryIsPreserved)
{
    auto target_domain = Domain {};
    for (std::uint32_t object = 1; object <= 65; ++object)
        target_domain.emplace_back(object);

    auto domains = Domains {};
    domains.push_back({ 0 });
    domains.push_back(std::move(target_domain));
    const auto graph = make_graph(std::move(domains), true, [](auto, auto, auto, std::uint32_t target) { return target == 65; });

    ASSERT_TRUE(graph.is_satisfiable());
    EXPECT_EQ(graph.get_domains()[0], (Domain { 0 }));
    EXPECT_EQ(graph.get_domains()[1], (Domain { 65 }));

    auto workspace = vefr::kckp::Workspace {};
    EXPECT_EQ(enumerate(graph, {}, workspace), (Extensions { { 0, 65 } }));
}
