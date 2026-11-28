k-cliques in k-partite graphs
=============================

``vefr/kckp/kckp.hpp`` and ``vefr/kckp/delta_kckp.hpp``, linked as ``vefr::vefr``.

.. cpp:namespace:: vefr::kckp

A k-partite graph has its vertices in k parts and edges only between parts. A k-clique of it takes one vertex of each
part, every two of them adjacent. Read a part as a variable, its vertices as the variable's values and an edge as two
values that go together: the k-cliques are then the assignments whose values are pairwise compatible. kckp enumerates
them.

.. code-block:: cpp

   #include <vefr/kckp/kckp.hpp>

   using V = urd::data<vefr::kckp::Vertex>;

   // Two parts, of the vertices 0, 1 and 2, 3; compatible are 0 with 2 and 1 with 3.
   const auto parts = urd::Store<urd::sequence<size_t>> { 2, 2 };
   const auto labels = urd::Store<urd::sequence<std::uint32_t>> { 0, 1, 2, 3 };
   auto matrix = vefr::kckp::CompatibilityMatrix(urd::graph_data<std::pair<V, V>> { labels.size(), {}, parts });
   matrix.add_edge(V(0), V(2));
   matrix.add_edge(V(1), V(3));
   const auto graph = vefr::kckp::Graph::create(true, matrix, labels, vefr::kckp::PartPairs {});

   auto workspace = vefr::kckp::Workspace {};
   vefr::kckp::KCKP(graph).for_each_clique(
       [&](const auto& clique)  // a vertex per part: 0 and 2, then 1 and 3
       {
           for (const auto vertex : clique)
               use(graph.label(vertex));
       },
       workspace);

.. cpp:struct:: Vertex

   A vertex is its number, ``urd::data<Vertex>``. The vertices of a part are numbered in a row, part after part.

.. cpp:type:: CompatibilityMatrix = urd::Store<urd::graph<urd::data<Vertex>>, urd::monotone, urd::partitioned, urd::undirected, urd::constant_adjacency>

   The compatible pairs as they are found: an urd graph over the sizes of the parts, to which edges are added.

.. cpp:class:: Graph

   A k-partite graph pruned to arc consistency: a vertex without a neighbour in some other part is in no clique and is
   removed, and so on until none is left to remove. The vertices that remain are renumbered. Each carries the label it
   was given, by which it is found again.

   .. cpp:function:: static Graph create(bool satisfiable, const CompatibilityMatrix& matrix, std::span<const std::uint32_t> labels, const PartPairs& universal)

      The graph of ``matrix``, whose vertex ``v`` has the label ``labels[v]``. The labels of a part are in increasing
      order. The pairs of parts in ``universal`` (``first * num_parts + second``, both ways) are taken as all adjacent.
      With ``satisfiable`` false the graph has no vertex.

   .. cpp:function:: bool is_satisfiable() const noexcept

      False if a part is empty: there is no clique then. Arc consistency alone does not promise one.

   .. cpp:function:: std::uint32_t label(urd::data<Vertex> v) const
   .. cpp:function:: std::optional<urd::data<Vertex>> find_vertex(size_t p, std::uint32_t label) const
   .. cpp:function:: auto part(size_t p) const

      The vertices of part ``p``.

.. cpp:struct:: Workspace

   The candidate sets and the partial clique of one enumeration, shaped after a graph on first use and reused from
   call to call. One per thread.

.. cpp:class:: KCKP

   Enumerates the cliques of a :cpp:class:`Graph`, which it refers to and which must outlive it.

   .. cpp:function:: template<typename Callback> void for_each_clique(Callback callback, Workspace& workspace) const

      Calls ``callback`` with each clique: its vertex in each part, by part.

   .. cpp:function:: template<typename Callback> void for_each_compatible_extension(std::span<const urd::data<Vertex>> prefix, Workspace& workspace, Callback callback) const

      ``prefix`` fixes the vertices of the first parts. Calls ``callback`` with the vertices of the remaining parts of
      each clique that starts with it.

.. cpp:class:: DeltaKCKP

   The incremental variant, for a graph that grows from one iteration to the next within a static :cpp:class:`Graph`.
   A ``PartitionedAdjacencyLayout`` says of each pair of parts whether nothing constrains it (``IMPLICIT``),
   the static graph alone (``STATIC_ONLY``), or edges added at runtime (``RUNTIME``).

   .. cpp:function:: template<typename Initializer> void update(Initializer&& initializer)

      Starts an iteration: ``initializer(delta_graph, full_graph)`` adds the iteration's new vertices and edges to
      both graphs.

   .. cpp:function:: template<typename Callback> void for_each_clique(Callback callback, Workspace& workspace) const

      Each clique of the full graph.

   .. cpp:function:: template<typename Callback> void for_each_delta_clique(Callback callback, Workspace& workspace) const

      Each clique with a vertex or an edge that is new in this iteration, once.
