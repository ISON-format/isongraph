# Changelog

All six ISONGraph ports — Python, JavaScript, TypeScript, Rust, C#, C++ —
share this file and, from 1.3.0, a single version number.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and the project uses [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- **Core Conformance Corpus** (`vectors/`): 37 executable ISON/ISONL
  documents with a per-port expectation each, run by the Python, TypeScript
  and JavaScript suites on every push. One golden fixture used to be the only
  thing saying the ports agree; the corpus says it per document, and records
  where they still do not (`vectors/README.md` § Findings):
  ison-ts/ison-js write the string `nan` bare where ison-py quotes it, and
  ids or values beyond 2^53 come back rounded in TS/JS unless the value
  happens to be exactly representable in binary64. (The corpus first
  recorded TS/JS accepting a MultiGraph document that every other port
  refuses; that is fixed under *Fixed* below.) The C++ column is `todo`
  until it gets a runner - admission is all-or-nothing per port.
- **Rust corpus runner** (`ison-graph-rs/tests/vectors.rs`, run by
  `cargo test`): the Rust column is filled from observed behaviour. The
  receipt posture is `KNOWN_DEFECT`, not `FULL`: Rust ids are strings, so
  every integer id is written back quoted (24 `defect` cells, RFC 0001), and
  the runner also surfaced a refused `nan`/`inf` document and a refused
  unknown block kind, each a Findings row in `vectors/README.md`.
- **C# corpus runner** (`ison-graph-cs/tests/IsonGraph.Tests/VectorsTests.cs`,
  run by `dotnet test`): 2 pass, 6 reject, 25 defect, posture `KNOWN_DEFECT`
  for the same reason as Rust, plus an integer beyond int64 kept as an exact
  string. Unlike Rust, C# loads the `nan`/`inf` document and writes it quoted
  as the spec says; like Rust it refuses an unknown block kind.
- **Duplicate-column vectors** (`structure/duplicate-column-node-id`,
  `-edge-source`, `-property`, and `serialization/duplicate-column-isonl`):
  a block that declares one column twice (`id id`, `source source`, `w w`)
  is out of domain, with the corpus-level reason `DUPLICATE_COLUMN`. Python,
  TypeScript, JavaScript, Rust and C# refuse it (`DuplicateColumnError`;
  Rust `GraphError::DuplicateColumn`), as the structural-column fix requires;
  C++ stays `todo` until it has a runner. Before that fix these documents
  loaded silently with the later value winning. The corpus digest changes.
- `scripts/corpus_digest.py` and `scripts/corpus_receipt.py`, which produce
  what ISONGraphExt pins: the corpus digest and a per-port Core Conformance
  Receipt with a derived posture.
- **Semantic golden corpus** (`vectors/semantic/`): 42 executable vectors,
  7 relations and 7 construction-time conditions for the draft graph-identity
  contract (ISONGraph-Semantic/2), run by the Python, TypeScript and
  JavaScript suites. Each vector states whether the document has a semantic
  identity (`identifiable` / `out_of_domain` with a reason), its normal form
  as a plain-text listing, and what each port does with it. No digest values
  yet: the digest encoding is not frozen, so `digest` reads
  `pending-G-ID-freeze` and the corpus is pinned by
  `python scripts/corpus_digest.py vectors/semantic`. It adds no behaviour to
  any port; it records what they do. New findings, each in
  `vectors/semantic/README.md`: ids `7` and `"007"` are refused as twins
  although they are different identities; floats that print with an exponent
  (`1e-7`, `1e16`) are written as exponent tokens and read back as strings; a
  conflicting undirected mirror row is skipped silently by every loader;
  list, dict and over-int64 property values are accepted and then rewritten
  as text in Python/JS or fail at `to_ison` in TS; a lone surrogate is
  accepted and cannot be encoded.
- `scripts/corpus_digest.py` leaves `semantic/` out of the Core corpus digest
  and `scripts/corpus_receipt.py` leaves it out of `corpus_commit`, so the six
  Core Conformance Receipts are unchanged by it.
- **`DuplicateColumnError`** (all six ports), a `GraphError` raised when a
  `nodes` or `edges` block declares the same column twice. It carries `block`
  and `column`. In Rust it is the variant `GraphError::DuplicateColumn(block,
  column)`. Adding a variant breaks an exhaustive `match` on `GraphError`.
  See *Changed - behaviour* below.

### Fixed

- **TypeScript/JavaScript refuse a MultiGraph document** (#4).
  `ISONGraph.fromIson` / `fromIsonl` now raise `GraphError` naming
  `ison-graph-multigraph-v1` instead of loading it as a simple graph, keeping
  `key` as an ordinary property and dropping `meta.graph` on output - as
  Python, Rust, C# and C++ already do. The corpus cell for
  `structure/multigraph-document` is now `reject:GraphError` for `ts` and
  `js`, and the TS receipt posture moves from `KNOWN_DEFECT` to `LOSSY_KNOWN`.
- **`meta.graph.directed` is validated in every port** (#5). A quoted
  `"false"` is a non-empty string; `Boolean()` / `bool()` made it `true` in
  Python, TypeScript and JavaScript, and Rust, C# and C++ skipped any value
  that was not a boolean - either way an undirected graph loaded as directed.
  All six ports now refuse anything but the bare tokens `true` and `false`
  with an error naming `meta.graph.directed` (`ValueError` in Python,
  `ParseError` in Rust, `GraphError` elsewhere). The corpus gains
  `structure/directed-non-boolean` for it. A `meta.graph` block with several
  `directed` rows still resolves differently (first row in Python, TS and JS,
  last row in Rust, C# and C++); the writers never emit more than one.
- **Python `MultiGraph` validates `meta.graph.directed` too.** The #5 fix
  covered `ISONGraph`, but `MultiGraph` has its own loader, which still did
  `bool(row["directed"])`: a quoted `"false"` loaded an undirected multigraph
  as directed, and the last `directed` row won. `MultiGraph.from_ison` /
  `from_isonl` now use the same check as `ISONGraph`: anything but the bare
  tokens raises `ValueError`, and the first row wins.
- **Python `compute_layout` orders node ids as TypeScript/JavaScript do**
  (#6). Python sorted by code point, the JS ports by UTF-16 code unit, so an
  id such as U+FF5E and an astral id such as U+1F600 were processed in
  opposite order and swapped positions. Python now sorts by UTF-16 code unit,
  which leaves TS/JS output untouched; Python output changes only for ids that
  mix astral characters with BMP characters of U+E000 or above. The order is
  now stated next to the bit-identical guarantee, with a parity test in
  Python, TypeScript, JavaScript and C# (C# already ordered by code unit; Rust
  and C++ have no layout).

### Changed - behaviour

Two identity bugs, found by an external review of 1.4.1. One makes the
libraries stricter, the other more permissive; read both. The first was
reproduced in all six ports and is fixed in all six. The second was
reproduced in Python, TypeScript and JavaScript and is fixed there; Rust, C#
and C++ treat ids as strings and were not affected.

- **A property can no longer overwrite a structural column (stricter).**
  `g.add_node("T", "a", id="b")` was accepted and written as

  ```
  nodes.T
  id id
  b b
  ```

  The reader keys a row by column name, so the second `id` replaced the
  first and the node came back as `b` - the original identity gone, with no
  error anywhere. Now refused, per context rather than globally:

  | Row | Reserved property names |
  |---|---|
  | node | `id` |
  | edge | `source`, `target` |
  | MultiGraph edge (Python) | `source`, `target`, `key` |

  A node may still carry `source` or `target`, an edge may still carry `id`,
  and a simple-graph edge may still carry `key`: none of those is a column in
  that row. The check runs in `add_node`, `update_node` and `add_edge`
  (`addNode`, `updateNode`, `addEdge`) before any state changes. Node and
  edge properties can be written to after creation, so serializing re-checks
  them and raises instead of emitting a duplicate column (Python, TypeScript,
  JavaScript, C# and C++; in Rust a graph's properties can only change
  through `update_node`, which checks). A document that declares a column
  twice is refused on load, in ISON and ISONL, with `DuplicateColumnError`.

  The error a refused call raises follows each port's existing convention:

  | Port | Refused property name | Duplicate column on load |
  |---|---|---|
  | Python, TypeScript, JavaScript | `InvalidPropertyNameError` | `DuplicateColumnError` |
  | Rust | `GraphError::InvalidIdentifier` | `GraphError::DuplicateColumn` |
  | C# | `ArgumentException` | `DuplicateColumnError` |
  | C++ | `std::invalid_argument` | `DuplicateColumnError` |

- **`"01"` and `1` are different ids, in either insertion order
  (more permissive).** Twins were decided by `int(text)`, so `"01"` counted
  as the twin of `1` when `1` was already present but not the other way
  round: `add_node("01")` then `add_node(1)` succeeded, the reverse raised
  `DuplicateNodeError`, and a document's byte output and loadability
  depended on row order. Only a canonical decimal spelling is a twin now
  (`0` or `-?[1-9][0-9]*`, RFC 0001 section 5.3):

  | Pair | Before | Now |
  |---|---|---|
  | `1` / `"1"`, `-1` / `"-1"`, `0` / `"0"` | refused | refused (unchanged) |
  | `"01"` / `1`, `"007"` / `7`, `"00"` / `0`, `"-0"` / `0` | order-dependent | both accepted |
  | `"+1"` / `1` | accepted | accepted (unchanged) |

  The same predicate decides reference resolution, so a `:T:01` that names no
  node no longer resolves silently to node `1`: it is an error, as is `:T:-0`.
  Reloading a graph that holds `"007"` and `7` now works in every order.

- **ISONQL `type:id` tokens follow the same rule (Python).** `int(text)` also
  accepts `"01"`, `"+1"`, `"-0"`, `"1_0"` (ten) and non-ASCII digits, so
  `person:01` addressed node `1` and `person:1_0` addressed node `10`. Those
  tokens now name the string ids they spell. TypeScript and JavaScript
  already compared `String(parseInt(x)) === x` here and are unchanged.
  (These last two items apply to Python, TypeScript and JavaScript only.)

The semantic corpus vector `ids/leading-zero-not-twin` is `pass:canonicalized`
in Python, TypeScript and JavaScript (it was `reject:DuplicateNodeError`),
with a `.canonical.ison` file because the canonical writer lists `"007"`
before `7`, and its finding is closed. Rust, C# and C++ are not changed by
this release for that vector and have no runner for it yet. Their
structural-column collision, which was the same as the others', is fixed as
described above.

### Migrating

- **Search your data for the first bug before upgrading.** A graph built with
  a property named `id` (or `source` / `target` on an edge) has been writing
  a second column for as long as it existed, in every port. Those files now
  raise `DuplicateColumnError` on load (`GraphError::DuplicateColumn` in
  Rust), which is the quickest way to find them. In Python:

  ```python
  from pathlib import Path
  from ison_graph import ISONGraph, DuplicateColumnError

  for path in Path("graphs").rglob("*.ison*"):
      loader = ISONGraph.from_isonl if path.suffix == ".isonl" else ISONGraph.from_ison
      try:
          loader(path.read_text(encoding="utf-8"))
      except DuplicateColumnError as e:
          print(path, e.block, e.column)
  ```

  The library cannot repair these files. The reader had already collapsed the
  two columns, so the original id is not recoverable from the file - rebuild
  it from the source data. Where the property was meant to be data, rename it
  (`id` -> `external_id`, `source` -> `origin`) at your boundary; where two
  records shared an overwritten id they may also have merged into one node.
- **Stricter calls now raise.** Code that passed `id=` to `add_node`, or
  `source=` / `target=` in an edge's properties, fails at the call instead of
  at reload. That was always a bug in the caller; the fix just makes it loud.
- **More ids are accepted.** If you refused `"01"`-style ids at your boundary
  only because the library did, that guard can go. If you relied on `"01"`
  resolving to node `1`, address it as `1`.
- **Nothing changes in the bytes of a valid graph.** Output for a graph that
  never hit either bug is identical to 1.4.1, so content-addressed caches
  stay warm.
- **Still open, unchanged here:** an integer id or property beyond 2^53
  comes back rounded in TypeScript and JavaScript, and ison-ts writes some
  strings bare that Python and JavaScript quote (`1e-7`, `+1`, `8.95E-14`).
  Both are in the parsers underneath, not in this repository. Until they are
  fixed, carry long numeric identifiers as strings.

## [1.4.1] — 2026-11-05

Four ways a graph's meaning changed between `dump` and `load`, found while
auditing Core as the identity base for ISONGraphExt. Each is fixed in
every port where it applies, with the same tests in each. A directed
graph's serialized bytes are unchanged, so the cross-port golden still
holds; only the cases that were already broken produce different output.

### Fixed

- **A negative integer node id did not survive reload.** `:p:-1` was
  resolved with `str.isdigit()`, which has no notion of a sign, so the
  reference came back as the string `"-1"`, no such node existed, and
  `from_ison`/`from_isonl` raised `NodeNotFoundError` on every edge to it -
  in `ISONGraph`, `MultiGraph` and the `query()` pattern parser alike.
  References and patterns now read `-?[0-9]+` as an integer, and resolve
  against the loaded node table first, so a *string* id `"-1"` is still
  found as a string. JS and TS already handled the sign; they gain the
  pattern-parser fix and the tests.

- **An undirected graph reloaded as directed.** The simple graph wrote no
  `meta.graph` block, so `directed=False` was lost on the wire and its two
  mirror rows came back as two independent directed edges. Worse,
  `{A->B, B->A}` directed and `{A-B}` undirected serialized to identical
  bytes. An undirected `ISONGraph` now writes `meta.graph` with
  `directed false`, exactly as `MultiGraph` already did, and reads it back,
  skipping the mirror row it has already reconstructed. Directed graphs
  write nothing new.

### Changed

- **Node ids are strings or signed integers, nothing else.** `1.5`, `True`
  and `None` were accepted as ids, written as `1.5` / `true` / `null`, and
  then no edge to them resolved on reload. They are now refused at
  `add_node` with `InvalidIdentifierError`. In JS/TS, `1.0` *is* the
  integer `1` and stays accepted; booleans, `null`, `undefined` and
  non-integer numbers are refused.

- **Non-finite floats are refused as property values.** `float('nan')` and
  `inf` have no ISON spelling: they were written bare and read back as the
  strings `"nan"` and `"inf"`. `add_node`, `add_edge`, `update_node` and
  the `ProtectedGraph` property updaters now raise the new
  `InvalidPropertyValueError` (a `GraphError`) before the value enters the
  graph. `update_node` also validates property *names* now, closing a gap
  that let a dotted or `#`-prefixed name in through the back door.

### Rust, C# and C++

These three ports now agree with the others on everything above that
their ids allow. An undirected graph writes and reads `meta.graph`, so
the Python-written undirected fixture is byte-identical in all six
ports and loads back undirected in each. A document written by the
Python `MultiGraph` is refused with a message naming it - it used to
fail as an "unknown block kind", as did any file carrying `meta.graph`.
Non-finite floats are refused on `add_node`, `add_edge` and
`update_node` (`InvalidPropertyValue` in Rust, `ArgumentException` in
C#, `std::invalid_argument` in C++), and `update_node` validates
property names as the other ports do.

What remains is that node ids are strings in these ports, so `1` and
`"1"` are one node there and two elsewhere, and the negative-id and
id-type changes have no equivalent. That is the next parity item, and
a breaking one.

## [1.4.0] — 2026-09-05

Rust, C# and C++ change their property API. Those three stored every value
as a string, so they serialized differently from Python, JS and TS - one
graph produced two different documents depending on which language wrote
it. They now use their parser's own value type.

### Changed — breaking (Rust, C#, C++ only)

- **Properties carry types.** `HashMap<String, String>` becomes
  `HashMap<String, ison_rs::Value>`, `Dictionary<string, string>` becomes
  `Dictionary<string, object?>`, and `map<string, string>` becomes
  `map<string, ison::Value>`. Not a new union - the parser already models
  exactly the types the format has, and keeping a second one beside it is
  what caused the split.

  ```
  # 1.3.0 (Rust, C#, C++)      # 1.4.0 - matching Python/JS/TS
  nodes.company                nodes.company
  id listed name staff         id listed name staff
  acme "false" "Acme" "42"     acme false "Acme Corp" 42
  ```

- **Rust callers use `props!`.** A `Vec` is homogeneous, so a literal mixing
  an int and a string cannot be written directly, and the orphan rule stops
  this crate adding `From` impls to `ison_rs::Value`. `props![("name",
  "Acme"), ("staff", 42i64)]` converts each value before collecting.
  `vec![("k", "v")]` no longer compiles for properties.

- **A number now compares as a number** in queries, rather than as a parse
  of its rendering. A string holding a number still compares numerically,
  so filters written against the old storage keep working. Schema
  validation is unchanged - it still validates the rendered text; making it
  type-aware is a separate change.

### Fixed

- The three string-only ports round-trip values without flattening them.
  Loading `42` gave back the string `"42"`, which then re-emitted quoted.

- **`schema-generator` emitted Python that could not run.** It imported
  `StringField`/`IntField`/`FloatField`/`BoolField` - the names the Rust, JS,
  TS, C# and C++ ports use - where Python has `String`/`Int`/`Float`/`Bool`;
  it called `.min_length()`/`.max_length()`, spelled `.min()`/`.max()` on
  Python's `String`; it called the singular `.node_type()`/`.edge_type()`;
  and it chained across lines without brackets, so the output was a syntax
  error regardless. Its tests asserted substrings and so passed throughout;
  they now execute the generated code.

### Known limitation

- **An integral float originated in JavaScript or TypeScript cannot be
  distinguished from an integer.** `1.0 === 1` in JS, so a JS-authored
  `{weight: 1.0}` emits `1` where Python emits `1.0`. This is a property of
  the language, not of ISONGraph. Values arriving *from* ISON keep their
  form in every port; only origination is affected. The shared test fixture
  deliberately contains no integral float for this reason.

## [1.3.0] — 2026-08-31

Serialized output changes in this release. A graph written by 1.3.0 is not
byte-identical to one written by 1.2.0, and identifiers that 1.2.0 accepted
are now refused at construction. Both changes remove ways the old code lost
data silently; see **Migrating** below.

### Changed — breaking

- **Every port now emits through its ISON parser's canonical writer.** Each
  port used to hand-roll its own ISON emitter beside the parser's, so ISON
  syntax had two implementations per language that had to agree forever.
  They did not: the id column was written unquoted, so a node id containing
  a space produced output that would not reparse, and a string id like `"1"`
  came back as the integer `1`.

  Blocks now sort by `kind.name` and columns sort within a block, so `edges`
  precedes `nodes` and column order is the writer's rather than the caller's.
  Strings that would otherwise reparse as numbers are quoted, which is what
  makes the round trip lossless.

  ```
  # 1.2.0                    # 1.3.0
  nodes.person               edges.KNOWS
  id name age                since source target
  1 Alice 30                 2020 :person:1 :person:2

  edges.KNOWS                nodes.person
  source target since        id age name
  :person:1 :person:2 2020   1 30 Alice
  ```

- **Unrepresentable identifiers are refused at construction.** Node types,
  node ids and relation types may no longer be empty or contain whitespace,
  `:` or `|`; types additionally may not contain `"` or `\` because they
  become block names, which ISONL cannot quote. Property names are checked
  against a wider set — they become ISON *field* names, where a leading `#`
  turns the header into a comment and loses the whole block.

  An audit of hostile values across all three identifier positions found 18
  of 24 combinations corrupting or crashing on round trip before this change.

- **Node ids that differ only by type are refused.** A reference carries no
  type, so `1` and `"1"` both write as `:p:1`. A graph holding both was
  addressable in memory and ambiguous on the wire; the second is now
  rejected when the first exists.

- **All six ports are on one version.** Python, JS and TS were at 1.2.0;
  Rust and C# at 1.0.0; C++ untagged. `ISONGraph 1.3.0` now means the same
  code in every language.

- **C++ requires ison-cpp >= 1.1.2.** `ison_graph.hpp` includes
  `ison_parser.hpp` rather than vendoring a copy, so an ISON fix arrives on
  the next build instead of when someone re-cuts the copy. CMake takes
  `ISON_CPP_INCLUDE_DIR` and fails configuration when the header is absent;
  a header older than 1.1.2 is a compile error rather than a behavioural
  difference.

### Added

- **`ison_graph.multigraph.MultiGraph`** (Python, experimental) — parallel
  edges keyed by a stable integer, so the same relationship can be recorded
  more than once between the same pair without inventing synthetic relation
  types. Serialized output carries an `ison-graph-multigraph-v1` marker, and
  plain `ISONGraph` refuses to load it rather than silently dropping the
  parallel edges.

- **`ison_graph.structural.ProtectedGraph`** (Python, experimental) —
  refuses properties that shadow structural fields, hands properties out as
  read-only views, and seals `type`/`id`/`rel_type`/`source`/`target` so an
  object cannot report an identity the graph's indexes never used.

- **`converters`** and **`schema-generator`** packages, with the crash bugs
  found while testing them fixed.

### Fixed

- Canonical serialization is genuinely insertion-order independent. Row
  order previously depended on the order rows were added whenever the first
  column tied.
- `from_ison` resolves references against the loaded nodes instead of
  guessing that a numeric-looking id is an integer, which silently broke
  graphs with string ids like `"1"`.
- Loaders take nodes before edges regardless of block order, which the
  canonical writer changed.
- Duplicate-edge imports no longer crash the CSV and GraphML converters.
- C++ tests assert with a macro that survives `NDEBUG`. All 134 assertions
  were compiled out under CMake's Release config, so the suite reported
  every case as passing while checking nothing.

### Migrating

- **Regenerate stored `.isong`/`.isonl` files** from source data, or accept
  that 1.3.0 output differs from 1.2.0. Content-addressed caches keyed on
  the old bytes will miss once.
- **Check identifiers.** If node ids or relation types contain whitespace,
  `:` or `|`, they were already corrupting on round trip — map them to
  graph-safe values at your boundary and translate back on the way out.
- **C++ users:** put `ison_parser.hpp` on your include path.

## [1.2.0] and earlier

Released before this file existed; see the git history.
