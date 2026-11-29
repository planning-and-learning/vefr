// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "vefr/kckp/kckp.hpp"

#include <algorithm>
#include <cstdint>
#include <urd/graphs.hpp>

namespace vefr::kckp
{

void Workspace::prepare(const Graph& graph)
{
    const auto wanted = graph.bounds();
    if (std::ranges::equal(bounds, wanted))
        return;

    bounds.assign(wanted.begin(), wanted.end());
    const auto parts = graph.empty_parts();
    candidates.clear();
    for (size_t depth = 0; depth < parts.size(); ++depth)
        for (const auto& part : parts)
            candidates.push_back(part);
    anchor_source = parts;
    scratch = parts;
    partition_bits.clear();
    partial_solution.resize(parts.size());
}

bool KCKP::seed_from_prefix(std::span<const urd::data<Vertex>> prefix, Workspace& workspace) const
{
    const auto& graph = *m_graph;
    workspace.prepare(graph);
    workspace.partition_bits.clear();
    workspace.partial_solution_size = static_cast<std::uint32_t>(prefix.size());

    for (std::uint32_t partition = 0; partition < prefix.size(); ++partition)
    {
        const auto vertex = prefix[partition];
        if (vertex.number >= graph.num_vertices() || graph.part_of(vertex) != partition)
            return false;

        workspace.partial_solution[partition] = vertex;
        workspace.partition_bits.insert(partition);
        for (std::uint32_t previous = 0; previous < partition; ++previous)
            if (!graph.adjacent(workspace.partial_solution[previous], vertex))
                return false;
    }

    if (prefix.size() == graph.num_parts())
        return true;

    for (auto partition = prefix.size(); partition < graph.num_parts(); ++partition)
    {
        auto& candidates = workspace.candidates_at(0, partition);
        candidates = graph.all(partition);
        for (std::uint32_t fixed_partition = 0; fixed_partition < prefix.size(); ++fixed_partition)
            urd::intersect_neighbours(graph.rows(), workspace.partial_solution[fixed_partition], partition, candidates);
        if (candidates.empty())
            return false;
    }
    return true;
}

std::uint32_t KCKP::choose_next_partition(std::uint32_t first_partition, const Workspace& workspace) const noexcept
{
    for (auto partition = first_partition; partition < m_graph->num_parts(); ++partition)
        if (!workspace.partition_bits.contains(partition))
            return partition;
    return std::numeric_limits<std::uint32_t>::max();
}

bool KCKP::update_candidates(std::uint32_t first_partition, urd::data<Vertex> source, size_t depth, Workspace& workspace) const
{
    for (auto partition = first_partition; partition < m_graph->num_parts(); ++partition)
    {
        if (workspace.partition_bits.contains(partition))
            continue;

        auto& next = workspace.candidates_at(depth + 1, partition);
        urd::intersect_neighbours(m_graph->rows(), source, partition, workspace.candidates_at(depth, partition), next);
        if (next.empty())
            return false;
    }
    return true;
}

}
