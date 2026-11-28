Layout
======

vefr has the layout every library of the chain has
(`brokkr: Layout <https://planning-and-learning.github.io/brokkr/directory_layout.html>`__): its public headers are
under ``include/vefr/``, and ``src/``, ``tests/unit/`` and ``python/`` follow them. vefr is small: most of it is one
header per algorithm family at the root of ``include/vefr/``, and only two directories. This page names its headers
and components, shows the directories of its Python bindings, and says where a source and a test go.

Components
----------

A component is a directory of ``include/vefr/``. vefr's Python package has one module, ``pyvefr``, which binds what
is bound of every header at its root; no component has a module of its own.

.. list-table::
   :header-rows: 1
   :widths: 14 22 20 44

   * - Component
     - Headers
     - Python module
     - What it holds
   * - kckp
     - ``include/vefr/kckp/``
     - not bound
     - The k-cliques of a k-partite graph: the graph of compatible pairs, pruned to arc consistency, and its
       enumeration (``kckp.hpp``); the incremental variant for a graph that grows from one iteration to the next,
       which enumerates the cliques with a new vertex or edge (``delta_kckp.hpp``). :doc:`kckp`.
   * - python
     - ``include/vefr/python/``
     - (the binders of ``pyvefr``)
     - ``bindings.hpp``: the Python bindings (nanobind) of vefr's algorithms for any graph class, one binder per
       algorithm, so that a library built on vefr binds them on its own graph classes.

Headers
-------

The algorithms are single headers at the root of ``include/vefr/``, so a table names them in place of a tree.

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Header
     - What it holds
   * - ``graphs.hpp``
     - What vefr's algorithms take: a graph by urd's graph concepts (``urd/graphs.hpp``), an urd graph or one of one's
       own with the same primitives, and a coloring of its vertices that lives outside the graph. :doc:`graphs`.
   * - ``algorithms.hpp``
     - Graph algorithms written on a graph's ranges: searches that report to a visitor, components, topological
       order, cycles and shortest paths; results are urd Stores keyed by vertex. :doc:`algorithms`.
   * - ``refinement.hpp``
     - Color refinement (1-WL) and the k-dimensional Weisfeiler-Leman algorithm, and the certificates they compute.
       :doc:`refinement`.
   * - ``nauty.hpp``
     - Canonical forms by nauty: a graph relabelled canonically, so that two graphs are isomorphic, colors kept,
       exactly when their canonical forms are equal. :doc:`nauty`.
   * - ``properties.hpp``
     - Properties of a graph's edges, read from its neighbours: loopless, multigraph, symmetric, simple undirected.
   * - ``reversed.hpp``
     - A graph read backwards: a view of a graph that keeps its in-edges, each edge from its target to its source.

.. code-block:: text

   include/vefr/
   ├── kckp/                   k-cliques in k-partite graphs, and incrementally as the graph grows
   └── python/                 the binders of vefr's algorithms for any graph class (nanobind)

Python
------

``python/src/module.cpp`` defines the extension (``pyvefr._pyvefr``), and ``python/src/pyvefr/`` is the package: its
``__init__.py`` imports the names from the extension, and ``bindings.cpp`` binds the types every graph shares
(``Edge``, ``ControlFlow``, ``Visitor``, the certificates, ``CanonicalForm``) and the two graph classes ``Graph`` and
``StaticGraph``, each with vefr's algorithms as its methods. The package has no subdirectory: nothing is bound per
component, and ``kckp`` is not bound.

The binders themselves are not in the package but public, in ``include/vefr/python/bindings.hpp``: a binder binds an
algorithm on a graph class it is given, so a downstream library calls them on its own graph classes, after it imports
``pyvefr`` for the shared types. ``python/tests/downstream/`` is such a module, built against the binders as a
downstream library builds one.

.. code-block:: text

   python/
   ├── examples/               Python examples, run by the tests
   ├── src/
   │   └── pyvefr/             pyvefr: the package, the shared types and the two graph classes
   └── tests/
       └── downstream/         a module binding vefr's algorithms on a graph class of its own

Sources, tests and benchmarks
-----------------------------

``src/`` and ``tests/unit/`` have the directories of ``include/vefr/``: a source and a test are in the directory of
the header they belong to.

- ``src/nauty.cpp`` defines what ``nauty.hpp`` declares, the call into nauty; the other root headers are templates
  and have no source. ``src/kckp/`` defines the kckp graph (``graphs.cpp``), its enumeration (``kckp.cpp``) and the
  incremental enumeration (``delta_kckp.cpp``).
- ``tests/unit/graphs.cpp`` tests the root headers (the algorithms, refinement, nauty, the properties, the reversed
  graph), ``tests/unit/kckp/`` the two kckp headers.
- ``python/tests/`` has no directories by component, as the package has none: ``test_graphs.py`` tests ``pyvefr``,
  ``test_examples.py`` runs the examples, and ``test_downstream.py`` the downstream module.
- vefr has no ``benchmarks/``.

Checks
------

brokkr's layout rules decide part of this page (``python -m pybrokkr.rules L1``): the files vefr may hold (L1.1), a
directory under ``tests/unit/`` names a component that exists under ``include/vefr/`` or ``src/`` (L1.3), and a unit
test under ``tests/unit/kckp/`` includes a header of kckp (L1.5).
