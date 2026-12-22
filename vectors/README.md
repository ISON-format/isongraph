# ISONGraph Core Conformance Corpus

Executable vectors proving **"same document → same meaning in every port"**.
Owned by Core. ISONGraphExt, ISONGraph Visualize and products consume it at a
pinned commit through the Core Conformance Receipt; they never copy or fork
it. A missing vector is added here.

## What it tests

Documents. Each vector is an ISON or ISONL text; each port loads it, checks
directedness and counts, writes it back and compares bytes. Construction-time
API refusals (NaN at `add_node`, float ids, property-name rules) cannot be
carried on the wire and are each port's unit tests, not this corpus. The
structural-column rule is split the same way: a property named `id`, `source`
or `target` is refused at construction (each port's unit tests), while the
document it would have produced - a block declaring one column twice, such as
`id id` - can be written down and is the `duplicate-column` vectors here.

Expected Semantic/2 digests are not yet included; the `digest` column is
reserved and `null`.

## Layout

    manifest.ison       the only index; every port parses it with its own ISON parser
    ids/ values/ structure/ serialization/
    ../scripts/corpus_digest.py    sha256 over sorted (path, bytes) of vectors/**
    ../scripts/corpus_receipt.py   per-port Core Conformance Receipt

Every file is UTF-8 without BOM, LF-only, ending in exactly one newline; the
`.gitattributes` rule `vectors/** text eol=lf` keeps it so on every platform.
Comparison is always `to_ison() + "\n"` against the file. A file ending in
`.isonl` is loaded with `from_isonl`.

## Manifest columns

| column | meaning |
|---|---|
| `id` | `<group>/<name>`, unique |
| `file` | path relative to this directory |
| `semantic` | `identifiable` or `out_of_domain` under ISONGraph-Semantic/2 |
| `reason` | why out of domain; `null` when identifiable. A Semantic/2 reason where the draft has one; otherwise a corpus-level reason for a document-level fact the API taxonomy has no use for (`AMBIGUOUS_NODE_REFERENCE`, `MULTIGRAPH_DOCUMENT`, `NON_BOOLEAN_DIRECTED`, `DUPLICATE_COLUMN`) |
| `directed` | expected `graph.directed` after load |
| `nodes`, `edges` | expected counts after load; `edges` counts stored records (an undirected edge counts 2) |
| `canonical` | sibling file holding the canonical output when the input is deliberately non-canonical; set iff some port is `pass:canonicalized` |
| `digest` | reserved; `null` |
| `python` `ts` `js` `rust` `cs` `cpp` | per-port expectation, below |

## Per-port expectation grammar

| value | the runner checks |
|---|---|
| `pass` | loads; directed and counts match; output is byte-identical to the file |
| `pass:canonicalized` | loads; counts match; output equals the `canonical` file and is idempotent |
| `pass:lossy` | loads; counts match; output differs for a documented port limitation; idempotent |
| `defect` | loads without raising but contradicts the spec; directed and counts are pinned to what the port does and output must be idempotent; a Findings row below must name the vector. On an `out_of_domain` vector the spec says to refuse (`nodes` and `edges` both 0), the counts are not pinned and the Findings row records what the port loaded |
| `reject:<ErrorName>` | loading raises that port's error class of that name (Rust: the `GraphError` variant name, e.g. `DuplicateNode`) |
| `todo` | no runner for this port yet |

Rules. Expectations are set from **observed** behaviour of the released port;
an observation that contradicts Semantic/2 becomes a Findings row, never a
weakened vector. **Port runner admission is atomic**: a column contains
`todo` iff the port's runner file is absent, so a port is either fully in or
not in. **Three postures never collapse**: `python = pass` on
`values/int-beyond-int64` says the port loads it; `semantic = out_of_domain`
says Semantic/2 assigns it no identity. `pass:lossy` is not conformance — a
consumer needing cross-port identity treats that port as `CORE_LOSSY` for the
input.

## Receipt

`python scripts/corpus_receipt.py --port <name>` prints one `meta.core_conformance_receipt`
row: core commit and version, semantic spec, corpus version/commit/digest,
port and version, the counts per expectation kind, and the derived posture
(`FULL`, `LOSSY_KNOWN`, `KNOWN_DEFECT`, `PARTIAL`, `INCONCLUSIVE`). Commits are
full SHAs. `NONCONFORMANT` is CI's verdict, not the script's: a receipt is
only meaningful for a green commit.

## Findings

| vector | ports | observed | spec says | status |
|---|---|---|---|---|
| values/nonfinite-as-text | ts, js | writer emits the strings `nan` / `inf` bare | ison-py quotes them (`"nan"`), so the same graph has two canonical byte forms | open - ISONCS writer divergence, needs an ison-ts/ison-js decision |
| ids/int64-extremes | ts, js | ids beyond 2^53 are read as binary64 and re-emitted rounded | 13-SEMANTIC-2 §1.2 JS binding rule: such input must arrive as BigInt or an exact integer token | known limitation - pass:lossy |
| values/int64-extreme-values | ts, js | as above for property values | as above | known limitation - pass:lossy |
| values/int-beyond-int64-inexact | ts, js | `100000000000000000001` is read as binary64 and re-emitted as `100000000000000000000`; the sibling `values/int-beyond-int64` (10^20) is `pass` only because that literal is exactly representable | as above - integers beyond 2^53 are not preserved unless exactly representable | known limitation - pass:lossy |
| values/int-vs-integral-float | ts, js | `1.0` is re-emitted as `1` | CHANGELOG 1.4.0 known limitation; Semantic/2 treats both as INT64(1) | known limitation - pass:lossy |
| ids/positive-int | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. The retyping also hides the value checks: compared with the quotes ignored, only the `int-beyond-int64` and `nonfinite` rows below differ. |
| ids/negative-int | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| ids/string-negative | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| ids/int64-extremes | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/int-vs-integral-float | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/negative-zero | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/fractional-float | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/int64-extreme-values | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/null-elision | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/nfd-vs-nfc | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/string-looks-typed | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| values/quoting | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| structure/directed-two-way | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| structure/undirected-basic | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| structure/undirected-mirror-conflict | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| structure/explicit-directed-true | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| structure/self-loop | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| serialization/non-canonical-order | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| serialization/undirected-basic-isonl | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| serialization/negative-int-isonl | rust, cs | node ids are strings: an integer id is read as `"1"` and written back quoted, so it changes type on a round trip | Semantic/2: INT64(1) and STRING("1") are different identities | open - RFC 0001. |
| ids/float-id | rust, cs | loads one node with the string id `"1.5"` | refused: INVALID_NODE_ID_TYPE | open - RFC 0001; counts not pinned (the spec expects no load) |
| ids/bool-id | rust, cs | loads one node with the string id `"true"` | refused: INVALID_NODE_ID_TYPE | open - RFC 0001; counts not pinned (the spec expects no load) |
| values/int-beyond-int64 | rust | the integer is parsed as a float and written `100000000000000000000.0` | INTEGER_OUT_OF_INT64: no identity assigned | open - RFC 0001 §2 |
| values/int-beyond-int64-inexact | rust | `100000000000000000001` comes back as the float `100000000000000000000.0` | as above | open - RFC 0001 §2 |
| values/int-beyond-int64 | cs | the integer is kept as the exact string `"100000000000000000000"`, so it changes type (INT64 to STRING) | INTEGER_OUT_OF_INT64: no identity assigned | open - RFC 0001 §2 |
| values/int-beyond-int64-inexact | cs | as above, `"100000000000000000001"`: exact digits, wrong type | as above | open - RFC 0001 §2 |
| values/nonfinite-as-text | rust | the load is refused (`InvalidPropertyValue`): `nan` / `inf` are parsed as non-finite floats and `add_node` rejects them | identifiable: they are the strings `"nan"` / `"inf"`, written quoted | open - ison-rs parses `nan` as a float |
| values/nonfinite-as-text | cs | loads and writes `"nan"` / `"inf"` quoted, as the spec says; the cell is `defect` only because the integer ids are retyped | identifiable | open - RFC 0001 |
| structure/unknown-block-kind | rust, cs | the load is refused (Rust `ParseError`, C# `GraphError`: unknown block kind `table`) | identifiable: unknown block kinds are skipped | open - Rust and C# are stricter than Python, TS and JS |
