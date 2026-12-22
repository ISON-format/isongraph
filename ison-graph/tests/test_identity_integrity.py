"""Identity integrity: a graph must reload without changing identity.

Written test-first for the Core review findings C01 (structural field
collision) and C03 (insertion-order dependent node admission). These tests
FAIL on 1.4.1; they describe the behaviour the fix must deliver.

C03 follows RFC 0001 section 5.3 / 6.4: two ids are twins only when their
canonical decimal spelling is identical (``1`` / ``"1"``, ``-1`` / ``"-1"``).
``"01"``, ``"007"``, ``"-0"`` and ``"+1"`` are not the canonical spelling of
any integer, so they are distinct identities from the integers they resemble.
"""

from __future__ import annotations

import itertools

import pytest

from ison_graph import (
    DuplicateNodeError,
    GraphError,
    ISONGraph,
)

# --------------------------------------------------------------------------
# C01 - structural fields cannot be overwritten by properties
# --------------------------------------------------------------------------


class TestStructuralFieldCollision:
    def test_node_property_named_id_is_rejected(self):
        g = ISONGraph()
        with pytest.raises(GraphError):
            g.add_node("T", "a", id="b")

    def test_rejected_add_leaves_graph_untouched(self):
        g = ISONGraph()
        g.add_node("T", "keep")
        with pytest.raises(GraphError):
            g.add_node("T", "a", id="b")
        assert not g.has_node("T", "a")
        assert g.node_count() == 1

    def test_update_node_cannot_introduce_id_property(self):
        g = ISONGraph()
        node = g.add_node("T", "a", name="x")
        with pytest.raises(GraphError):
            g.update_node("T", "a", id="b")
        assert dict(node.properties) == {"name": "x"}

    def test_mutated_property_dict_is_caught_before_serialization(self):
        """Callers can write ``node.properties`` directly; the writer must not
        emit a document with two ``id`` columns."""
        g = ISONGraph()
        node = g.add_node("T", "a")
        node.properties["id"] = "b"
        with pytest.raises(GraphError):
            g.to_ison()
        with pytest.raises(GraphError):
            g.to_isonl()

    def test_mutated_edge_property_dict_is_caught_before_serialization(self):
        g = ISONGraph()
        g.add_node("T", "a")
        g.add_node("T", "b")
        edge = g.add_edge("R", ("T", "a"), ("T", "b"))
        edge.properties["source"] = ":T:b"
        with pytest.raises(GraphError):
            g.to_ison()

    def test_ordinary_names_that_resemble_structural_ones_stay_legal(self):
        """Only the names that are really columns in that context are reserved:
        a node may carry ``source``/``target``, an edge may carry ``id``."""
        g = ISONGraph()
        g.add_node("T", "a", source="s", target="t")
        g.add_node("T", "b")
        g.add_edge("R", ("T", "a"), ("T", "b"), id="e1")
        h = ISONGraph.from_ison(g.to_ison())
        assert h.get_node("T", "a").properties == {"source": "s", "target": "t"}
        assert h.to_ison() == g.to_ison()

    def test_duplicate_node_column_in_a_document_is_refused(self):
        with pytest.raises(GraphError):
            ISONGraph.from_ison("nodes.T\nid id\nb b")

    def test_duplicate_edge_column_in_a_document_is_refused(self):
        doc = "nodes.T\nid\n1\n2\nedges.R\nsource target source\n:T:1 :T:2 :T:2"
        with pytest.raises(GraphError):
            ISONGraph.from_ison(doc)

    def test_duplicate_column_in_isonl_is_refused(self):
        with pytest.raises(GraphError):
            ISONGraph.from_isonl("nodes.T|id id|b b")


# --------------------------------------------------------------------------
# C03 - admission and reference lookup do not depend on insertion order
# --------------------------------------------------------------------------

# (a, b): two ids that are NOT twins - the second is not the canonical
# spelling of the integer it looks like.
NOT_TWINS = [("01", 1), ("007", 7), ("-0", 0), ("+1", 1), ("00", 0)]

# Genuine twins: same canonical spelling, differing only by int/str kind.
TWINS = [(1, "1"), (-1, "-1"), (0, "0"), (10, "10")]


def _build(order, edge=True):
    g = ISONGraph()
    for node_id in order:
        g.add_node("T", node_id)
    if edge and len(order) == 2:
        g.add_edge("R", ("T", order[0]), ("T", order[1]))
    return g


class TestOrderIndependentAdmission:
    @pytest.mark.parametrize("a,b", NOT_TWINS)
    @pytest.mark.parametrize("flip", [False, True], ids=["ab", "ba"])
    def test_non_twins_are_admitted_in_either_order(self, a, b, flip):
        order = (b, a) if flip else (a, b)
        g = _build(order)
        assert g.has_node("T", a) and g.has_node("T", b)
        assert g.node_count() == 2

    @pytest.mark.parametrize("a,b", NOT_TWINS)
    def test_non_twins_survive_a_round_trip_as_two_nodes(self, a, b):
        g = _build((a, b))
        h = ISONGraph.from_ison(g.to_ison())
        assert h.node_count() == 2
        assert h.has_node("T", a) and h.has_node("T", b)
        assert h.has_edge("R", ("T", a), ("T", b))
        assert h.to_ison() == g.to_ison()

    @pytest.mark.parametrize("a,b", NOT_TWINS)
    def test_bytes_do_not_depend_on_insertion_order(self, a, b):
        first = _build((a, b), edge=False).to_ison()
        second = _build((b, a), edge=False).to_ison()
        assert first == second

    @pytest.mark.parametrize("a,b", TWINS)
    @pytest.mark.parametrize("flip", [False, True], ids=["ab", "ba"])
    def test_real_twins_are_still_refused_in_either_order(self, a, b, flip):
        first, second = (b, a) if flip else (a, b)
        g = ISONGraph()
        g.add_node("T", first)
        with pytest.raises(DuplicateNodeError):
            g.add_node("T", second)
        assert g.node_count() == 1

    def test_every_permutation_gives_the_same_verdict_and_bytes(self):
        ids = ["01", 1, "-0", 0, "007", 7]
        outcomes = set()
        for order in itertools.permutations(ids):
            g = ISONGraph()
            for node_id in order:
                g.add_node("T", node_id)
            outcomes.add(g.to_ison())
        assert len(outcomes) == 1

    def test_failed_add_leaves_indexes_unchanged(self):
        g = ISONGraph()
        g.add_node("T", 1)
        with pytest.raises(DuplicateNodeError):
            g.add_node("T", "1")
        assert g.node_count() == 1
        assert g.get_node("T", 1).id == 1


class TestReferenceResolution:
    def test_reference_to_a_missing_padded_id_does_not_reach_the_integer(self):
        """``:T:01`` names the string "01". With only node 1 present it must
        not silently resolve to 1."""
        doc = "nodes.T\nid\n1\n2\nedges.R\nsource target\n:T:01 :T:2"
        with pytest.raises(GraphError):
            ISONGraph.from_ison(doc)

    def test_padded_reference_reaches_the_padded_node_when_present(self):
        doc = (
            'nodes.T\nid\n"01"\n1\n'
            "edges.R\nsource target\n:T:01 :T:1"
        )
        g = ISONGraph.from_ison(doc)
        assert g.has_edge("R", ("T", "01"), ("T", 1))
        assert not g.has_edge("R", ("T", 1), ("T", 1))

    def test_canonical_reference_still_resolves_to_the_integer(self):
        doc = "nodes.T\nid\n1\n2\nedges.R\nsource target\n:T:1 :T:2"
        g = ISONGraph.from_ison(doc)
        assert g.has_edge("R", ("T", 1), ("T", 2))

    def test_negative_zero_text_is_a_string_reference(self):
        doc = "nodes.T\nid\n0\n1\nedges.R\nsource target\n:T:-0 :T:1"
        with pytest.raises(GraphError):
            ISONGraph.from_ison(doc)


class TestRemovalAndReinsertion:
    def test_removing_one_non_twin_keeps_the_other(self):
        g = _build(("01", 1), edge=False)
        g.remove_node("T", "01")
        assert not g.has_node("T", "01")
        assert g.has_node("T", 1)

    def test_remove_then_reinsert_either_kind(self):
        g = ISONGraph()
        g.add_node("T", 1)
        g.remove_node("T", 1)
        g.add_node("T", "01")
        g.add_node("T", 1)
        assert g.node_count() == 2


class TestIsonqlReferenceSpelling:
    """An ISONQL ``type:id`` token follows the same rule as a document
    reference: only a canonical decimal spelling names an integer."""

    @pytest.fixture
    def parser(self):
        from ison_graph.query import ISONQLParser

        return ISONQLParser()

    @pytest.mark.parametrize("text,expected", [
        ("1", 1), ("-1", -1), ("0", 0), ("10", 10),
    ])
    def test_canonical_spelling_is_an_integer(self, parser, text, expected):
        node_ref = parser._parse_node_ref(f"T:{text}")
        assert node_ref == ("T", expected)
        assert type(node_ref[1]) is int

    @pytest.mark.parametrize("text", ["01", "007", "-0", "+1", "1_0", "00", "٣"])
    def test_non_canonical_spelling_stays_a_string(self, parser, text):
        """``int("1_0")`` is 10, ``int("+1")`` is 1 and ``int("٣")`` is 3, but
        none of them is the spelling of that integer."""
        assert parser._parse_node_ref(f"T:{text}") == ("T", text)


class TestStructuralFieldContexts:
    """Reserved names are per context, and the errors say which."""

    def test_reserved_name_error_names_the_property_and_the_reason(self):
        from ison_graph import InvalidPropertyNameError

        g = ISONGraph()
        with pytest.raises(InvalidPropertyNameError, match="structural column"):
            g.add_node("T", "a", id="b")

    def test_simple_graph_edge_may_carry_a_key_property(self):
        g = ISONGraph()
        g.add_node("T", "a")
        g.add_node("T", "b")
        g.add_edge("R", ("T", "a"), ("T", "b"), key="k1")
        h = ISONGraph.from_ison(g.to_ison())
        assert h.to_ison() == g.to_ison()

    def test_duplicate_column_error_is_specific(self):
        from ison_graph import DuplicateColumnError

        with pytest.raises(DuplicateColumnError) as info:
            ISONGraph.from_ison("nodes.T\nid id\nb b")
        assert info.value.column == "id"
        assert info.value.block == "nodes.T"

    def test_unrelated_blocks_may_repeat_a_column_name(self):
        """Only the blocks the graph reads are checked."""
        doc = "nodes.T\nid\n1\n\ntable.other\na a\n1 2"
        assert ISONGraph.from_ison(doc).node_count() == 1


class TestMultiGraphStructuralFields:
    @staticmethod
    def _graph():
        from ison_graph.multigraph import MultiGraph

        g = MultiGraph()
        g.add_node("T", "a")
        g.add_node("T", "b")
        return g

    def test_node_id_property_is_rejected(self):
        with pytest.raises(GraphError):
            self._graph().add_node("T", "c", id="d")

    def test_mutated_edge_key_property_is_caught_at_serialization(self):
        g = self._graph()
        edge = g.add_edge("R", ("T", "a"), ("T", "b"))
        edge.properties["key"] = 7
        with pytest.raises(GraphError):
            g.to_ison()

    def test_duplicate_key_column_in_a_document_is_refused(self):
        from ison_graph.multigraph import MultiGraph

        doc = (
            "meta.graph\nformat version directed\n"
            '"ison-graph-multigraph-v1" 1 true\n\n'
            "nodes.T\nid\na\nb\n\n"
            "edges.R\nsource target key key\n:T:a :T:b 0 1"
        )
        with pytest.raises(GraphError):
            MultiGraph.from_ison(doc)
