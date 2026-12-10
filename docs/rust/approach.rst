Approach
========

This page gives the reasons behind the shape of the interface. How to use it
is on :doc:`usage`. The metkit API takes and returns eckit types: data
handles, messages, streams and configuration. Those, ``eckit::init`` and the
eckit error classes are documented in the Rust Interface chapter of the eckit
documentation.

Two Crates
----------

``metkit-sys``
   Unsafe bindings to the C++ library, built on `cxx <https://cxx.rs>`_.

   * :ref:`Builds libmetkit from source or links an installed one <rust/building:Building the Rust Crates>`.
   * :ref:`Exposes the metkit CMake options as Cargo features <rust/building:Cargo Features>`.
   * Converts metkit and eckit exceptions into typed errors.

``metkit``
   Safe Rust API over ``metkit-sys``.

   * :ref:`metkit::Result and a matchable metkit::Error <rust/usage:Errors>`.
   * :ref:`Expansion state as a type parameter <rust/approach:Request State>`.
   * Iterators for :ref:`parsed requests <rust/usage:Parsing Requests>`.
   * eckit types for :ref:`messages <rust/usage:Messages>`,
     :ref:`streams <rust/usage:Streams>` and
     :ref:`retrieval <rust/usage:Retrieving from MARS>`.

Request State
-------------

A MARS request names fields by keyword values. As written by a person it
is shorthand: ``param=t`` for ``param=130``, ``step=0/to/12/by/6`` for
``step=0/6/12``; keywords left out take defaults. Expansion runs the
MARS language over the request and turns the shorthand into the full form
(:ref:`rust/usage:Expansion`). Building a hypercube and retrieving from a
server both need the full form: a hypercube counts combinations of values,
so the three steps have to be three values first.

In C++ one ``MarsRequest`` class holds requests in both conditions and the
caller has to remember which one it has. The Rust type records it as a type
parameter. ``MarsRequest<Raw>`` holds the values as given and is the only
state with ``set``, ``unset`` and ``set_verb``. ``MarsRequest<Expanded>``
comes only from ``expand``, from the parsers ``metkit::parse`` and
``str::parse`` or from ``from_trusted``, which tags text as expanded on the
caller's word; ``set_trusted`` edits it under the same contract.
``HyperCube::new`` and ``MarsRequestHandle::new`` take
``&MarsRequest<Expanded>``, so a request that has not been through
``expand`` or a parser does not compile there; ``from_trusted`` is the one
way round that.

Error Type
----------

``metkit::Error`` nests ``eckit::Error`` instead of copying its variants, so
an eckit exception thrown inside metkit is the same value it would be coming
from eckit itself. Rust code matches on the class the way C++ code catches
it.
