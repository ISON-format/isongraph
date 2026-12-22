/**
 * Tests for ison-graph-cpp
 */

#include "../include/ison_graph.hpp"
#include <iostream>
#include <cassert>
#include <stdexcept>

using namespace ison_graph;

// Test helpers
#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " #name "... "; \
    try { \
        test_##name(); \
        std::cout << "PASSED" << std::endl; \
    } catch (const std::exception& e) { \
        std::cout << "FAILED: " << e.what() << std::endl; \
        failed++; \
    } \
    total++; \
} while(0)

// =============================================================================
// Node Tests
// =============================================================================

TEST(add_and_get_node) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}, {"age", "30"}});

    const Node& node = graph.getNode("person", "1");
    assert(node.type == "person");
    assert(node.id == "1");
    assert(ison_graph::valueToText(node.properties.at("name")) == "Alice");
    assert(ison_graph::valueToText(node.properties.at("age")) == "30");
}

TEST(duplicate_node) {
    ISONGraph graph("test");
    graph.addNode("person", "1");

    bool threw = false;
    try {
        graph.addNode("person", "1");
    } catch (const DuplicateNodeError&) {
        threw = true;
    }
    assert(threw);
}

TEST(node_not_found) {
    ISONGraph graph("test");

    bool threw = false;
    try {
        graph.getNode("person", "999");
    } catch (const NodeNotFoundError&) {
        threw = true;
    }
    assert(threw);
}

TEST(has_node) {
    ISONGraph graph("test");
    graph.addNode("person", "1");

    assert(graph.hasNode("person", "1"));
    assert(!graph.hasNode("person", "999"));
}

TEST(remove_node) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    graph.removeNode("person", "1");
    assert(!graph.hasNode("person", "1"));
    assert(graph.edgeCount() == 0);
}

TEST(update_node) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}});
    graph.updateNode("person", "1", {{"age", "31"}});

    const Node& node = graph.getNode("person", "1");
    assert(ison_graph::valueToText(node.properties.at("name")) == "Alice");
    assert(ison_graph::valueToText(node.properties.at("age")) == "31");
}

TEST(node_count) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("company", "100");

    assert(graph.nodeCount() == 3);
    assert(graph.nodeCount("person") == 2);
    assert(graph.nodeCount("company") == 1);
}

TEST(node_types) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("company", "100");

    auto types = graph.nodeTypes();
    assert(types.size() == 2);
}

// =============================================================================
// Edge Tests
// =============================================================================

TEST(add_and_has_edge) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"}, {{"since", "2020"}});

    assert(graph.hasEdge("KNOWS", {"person", "1"}, {"person", "2"}));
    assert(!graph.hasEdge("KNOWS", {"person", "2"}, {"person", "1"}));
}

TEST(edge_to_nonexistent_node) {
    ISONGraph graph("test");
    graph.addNode("person", "1");

    bool threw = false;
    try {
        graph.addEdge("KNOWS", {"person", "1"}, {"person", "999"});
    } catch (const NodeNotFoundError&) {
        threw = true;
    }
    assert(threw);
}

TEST(duplicate_edge) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    bool threw = false;
    try {
        graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    } catch (const DuplicateEdgeError&) {
        threw = true;
    }
    assert(threw);
}

TEST(remove_edge) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    graph.removeEdge("KNOWS", {"person", "1"}, {"person", "2"});
    assert(!graph.hasEdge("KNOWS", {"person", "1"}, {"person", "2"}));
}

TEST(edge_count) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addNode("company", "100");

    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});
    graph.addEdge("WORKS_AT", {"person", "1"}, {"company", "100"});

    assert(graph.edgeCount() == 3);
    assert(graph.edgeCount("KNOWS") == 2);
}

TEST(undirected_add_edge_returns_forward_edge) {
    ISONGraph graph("test", false);  // undirected
    graph.addNode("person", "1");
    graph.addNode("person", "2");

    // addEdge returns the FORWARD edge by value (not a dangling reference to
    // the reverse edge that undirected graphs also store)
    Edge edge = graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"}, {{"since", "2020"}});
    assert(edge.source.id == "1");
    assert(edge.target.id == "2");
    assert(edge.relType == "KNOWS");
    assert(ison_graph::valueToText(edge.properties.at("since")) == "2020");

    // Both directions stored
    assert(graph.hasEdge("KNOWS", {"person", "1"}, {"person", "2"}));
    assert(graph.hasEdge("KNOWS", {"person", "2"}, {"person", "1"}));
}

TEST(undirected_remove_edge_removes_both_directions) {
    ISONGraph graph("test", false);  // undirected
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    graph.removeEdge("KNOWS", {"person", "1"}, {"person", "2"});
    assert(!graph.hasEdge("KNOWS", {"person", "1"}, {"person", "2"}));
    assert(!graph.hasEdge("KNOWS", {"person", "2"}, {"person", "1"}));
    assert(graph.edgeCount() == 0);

    // Removing by the reverse direction also removes both
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.removeEdge("KNOWS", {"person", "2"}, {"person", "1"});
    assert(!graph.hasEdge("KNOWS", {"person", "1"}, {"person", "2"}));
    assert(!graph.hasEdge("KNOWS", {"person", "2"}, {"person", "1"}));
    assert(graph.edgeCount() == 0);
}

TEST(node_type_id_with_colon_rejected) {
    ISONGraph graph("test");

    bool threw = false;
    try {
        graph.addNode("per:son", "1");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        graph.addNode("person", "1:2");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    assert(graph.nodeCount() == 0);
}

// ':' and '|' are structurally significant to the wire format ('type:id'
// references, ISONL columns); allowing them in a node type, node id, or
// relationship type builds a graph that throws on toIson()/toIsonl()
// round-trip instead of failing loudly at construction.
TEST(node_type_id_with_pipe_rejected) {
    ISONGraph graph("test");

    bool threw = false;
    try {
        graph.addNode("per|son", "1");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        graph.addNode("person", "1|2");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    assert(graph.nodeCount() == 0);
}

TEST(edge_rel_type_with_colon_or_pipe_rejected) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");

    bool threw = false;
    try {
        graph.addEdge("KN:OWS", {"person", "1"}, {"person", "2"});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        graph.addEdge("KN|OWS", {"person", "1"}, {"person", "2"});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    assert(graph.edgeCount() == 0);
}

TEST(unrepresentable_identifiers_are_rejected) {
    // Whitespace and empty used to be accepted and then blow up on round
    // trip: ':a b:1' splits mid-reference, and an id column holding 'a b'
    // reparses as two values. Rejected at construction instead.
    const char* bad[] = {"a b", "a\tb", "a\nb", ""};
    for (int i = 0; i < 4; ++i) {
        ISONGraph g1;
        bool threw = false;
        try { g1.addNode(bad[i], "1"); } catch (const std::invalid_argument&) { threw = true; }
        assert(threw);
        ISONGraph g2;
        threw = false;
        try { g2.addNode("p", bad[i]); } catch (const std::invalid_argument&) { threw = true; }
        assert(threw);
    }

    // ISONL cannot quote a block name, so types are stricter than ids.
    ISONGraph g3;
    bool threw = false;
    try { g3.addNode("a\"b", "1"); } catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
    g3.addNode("p", "a\"b");  // fine as an id: a value, not a name
}

// =============================================================================
// Traversal Tests
// =============================================================================

TEST(neighbors) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "3"});

    auto friends = graph.neighbors({"person", "1"}, "KNOWS");
    assert(friends.size() == 2);
}

TEST(neighbors_both_directions) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "3"}, {"person", "2"});

    auto connections = graph.neighbors({"person", "2"}, "KNOWS", Direction::Both);
    assert(connections.size() == 2);
}

TEST(multi_hop) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});

    auto twoHops = graph.multiHop({"person", "1"}, "KNOWS", 2);
    assert(twoHops.size() == 1);
    assert(twoHops[0].id == "3");
}

TEST(multi_hop_range) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addNode("person", "4");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});
    graph.addEdge("KNOWS", {"person", "3"}, {"person", "4"});

    auto inRange = graph.multiHopRange({"person", "1"}, "KNOWS", 1, 3);
    assert(inRange.size() == 3);
}

// =============================================================================
// Path Finding Tests
// =============================================================================

TEST(shortest_path) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});

    auto path = graph.shortestPath({"person", "1"}, {"person", "3"}, "KNOWS");
    assert(path.has_value());
    assert(path->length() == 2);
    assert(path->nodes.size() == 3);
}

TEST(no_path) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");

    auto path = graph.shortestPath({"person", "1"}, {"person", "2"});
    assert(!path.has_value());
}

TEST(path_exists) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    assert(graph.pathExists({"person", "1"}, {"person", "2"}));
    assert(!graph.pathExists({"person", "1"}, {"person", "3"}));
}

// =============================================================================
// Graph Analysis Tests
// =============================================================================

TEST(degree) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "3"}, {"person", "2"});

    assert(graph.outDegree({"person", "1"}) == 1);
    assert(graph.inDegree({"person", "2"}) == 2);
}

TEST(is_connected) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    assert(graph.isConnected());

    graph.addNode("person", "3");
    assert(!graph.isConnected());
}

// =============================================================================
// Serialization Tests
// =============================================================================

TEST(to_ison) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}});
    graph.addNode("person", "2", {{"name", "Bob"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    std::string ison = graph.toIson();
    assert(ison.find("nodes.person") != std::string::npos);
    assert(ison.find("edges.KNOWS") != std::string::npos);
    assert(ison.find("Alice") != std::string::npos);
}

TEST(to_isonl) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "1"});  // self-loop for simplicity

    std::string isonl = graph.toIsonl();
    assert(isonl.find("nodes.person|") != std::string::npos);
    assert(isonl.find("edges.KNOWS|") != std::string::npos);
}

// =============================================================================
// Fluent API Tests
// =============================================================================

TEST(fluent_traversal) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("company", "100");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("WORKS_AT", {"person", "2"}, {"company", "100"});

    auto result = GraphTraversal(graph, {"person", "1"})
        .hop("KNOWS")
        .hop("WORKS_AT")
        .collect();

    assert(result.size() == 1);
    assert(result[0].type == "company");
    assert(result[0].id == "100");
}

TEST(fluent_count) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});

    size_t count = GraphTraversal(graph, {"person", "1"})
        .hops(2, "KNOWS")
        .count();

    assert(count == 1);
}

TEST(fluent_filter) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}});
    graph.addNode("person", "2", {{"name", "Bob"}});
    graph.addNode("person", "3", {{"name", "Charlie"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "3"});

    auto result = GraphTraversal(graph, {"person", "1"})
        .hop("KNOWS")
        .filter([](const Node& n) { return ison_graph::valueToText(n.properties.at("name")) == "Bob"; })
        .collect();

    assert(result.size() == 1);
    assert(result[0].id == "2");
}

// =============================================================================
// Deserialization Tests
// =============================================================================

TEST(from_ison) {
    std::string isonText = R"(
nodes.person
id name age
alice Alice 30
bob Bob 25

edges.KNOWS
source target since
:person:alice :person:bob 2020
)";

    auto graph = ISONGraph::fromIson(isonText, "test");
    assert(graph.nodeCount() == 2);
    assert(graph.edgeCount() == 1);
    assert(graph.hasNode("person", "alice"));
    assert(graph.hasNode("person", "bob"));
    assert(graph.hasEdge("KNOWS", {"person", "alice"}, {"person", "bob"}));
}

TEST(from_isonl) {
    std::string isonlText =
        "nodes.person|id name age|alice Alice 30\n"
        "nodes.person|id name age|bob Bob 25\n"
        "edges.KNOWS|source target since|:person:alice :person:bob 2020\n";

    auto graph = ISONGraph::fromIsonl(isonlText, "test");
    assert(graph.nodeCount() == 2);
    assert(graph.edgeCount() == 1);
    assert(graph.hasNode("person", "alice"));
    assert(graph.hasEdge("KNOWS", {"person", "alice"}, {"person", "bob"}));
}

TEST(ison_roundtrip_special_values) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {
        {"name", "Alice Smith"},          // space
        {"bio", "likes|pipes"},           // pipe
        {"note", "line1\nline2"},         // newline
        {"nick", ""},                     // empty
        {"quote", "she said \"hi\""}      // embedded quotes
    });
    graph.addNode("person", "2", {{"name", "Bob"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"}, {{"how", "at a party"}});

    auto restored = ISONGraph::fromIson(graph.toIson(), "test");
    assert(restored.nodeCount() == 2);
    assert(restored.edgeCount() == 1);
    const Node& node = restored.getNode("person", "1");
    assert(ison_graph::valueToText(node.properties.at("name")) == "Alice Smith");
    assert(ison_graph::valueToText(node.properties.at("bio")) == "likes|pipes");
    assert(ison_graph::valueToText(node.properties.at("note")) == "line1\nline2");
    assert(ison_graph::valueToText(node.properties.at("nick")) == "");
    assert(ison_graph::valueToText(node.properties.at("quote")) == "she said \"hi\"");
    auto edge = restored.getEdge("KNOWS", {"person", "1"}, {"person", "2"});
    assert(ison_graph::valueToText(edge.properties.at("how")) == "at a party");
}

TEST(isonl_roundtrip_special_values) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {
        {"name", "Alice Smith"},
        {"bio", "likes|pipes"},
        {"note", "line1\nline2"},
        {"nick", ""}
    });
    graph.addNode("person", "2", {{"name", "Bob"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"}, {{"how", "at a party"}, {"tag", "a|b"}});

    auto restored = ISONGraph::fromIsonl(graph.toIsonl(), "test");
    assert(restored.nodeCount() == 2);
    assert(restored.edgeCount() == 1);
    const Node& node = restored.getNode("person", "1");
    assert(ison_graph::valueToText(node.properties.at("name")) == "Alice Smith");
    assert(ison_graph::valueToText(node.properties.at("bio")) == "likes|pipes");
    assert(ison_graph::valueToText(node.properties.at("note")) == "line1\nline2");
    assert(ison_graph::valueToText(node.properties.at("nick")) == "");
    auto edge = restored.getEdge("KNOWS", {"person", "1"}, {"person", "2"});
    assert(ison_graph::valueToText(edge.properties.at("how")) == "at a party");
    assert(ison_graph::valueToText(edge.properties.at("tag")) == "a|b");
}

TEST(from_ison_missing_id_column_throws) {
    std::string isonText =
        "nodes.person\n"
        "name age\n"
        "Alice 30\n";

    bool threw = false;
    try {
        ISONGraph::fromIson(isonText, "test");
    } catch (const GraphError&) {
        threw = true;
    }
    assert(threw);
}

TEST(from_isonl_missing_id_column_throws) {
    std::string isonlText = "nodes.person|name age|Alice 30\n";

    bool threw = false;
    try {
        ISONGraph::fromIsonl(isonlText, "test");
    } catch (const GraphError&) {
        threw = true;
    }
    assert(threw);
}

TEST(from_ison_edge_before_node_throws) {
    std::string isonText =
        "edges.KNOWS\n"
        "source target\n"
        ":person:alice :person:bob\n";

    bool threw = false;
    try {
        ISONGraph::fromIson(isonText, "test");
    } catch (const GraphError&) {
        threw = true;
    }
    assert(threw);
}

// =============================================================================
// Additional Analysis Tests
// =============================================================================

TEST(has_cycle) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});

    assert(!graph.hasCycle());

    // Create a cycle
    graph.addEdge("KNOWS", {"person", "3"}, {"person", "1"});
    assert(graph.hasCycle());
}

TEST(has_cycle_undirected_single_edge_no_false_positive) {
    ISONGraph graph("test", false);  // undirected
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    // A single undirected edge (stored as two directed edges) is NOT a cycle
    assert(!graph.hasCycle());

    // A chain is not a cycle either
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});
    assert(!graph.hasCycle());

    // Closing the triangle IS a cycle
    graph.addEdge("KNOWS", {"person", "3"}, {"person", "1"});
    assert(graph.hasCycle());
}

TEST(has_cycle_per_rel_type) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "1"});  // cycle in KNOWS
    graph.addEdge("LIKES", {"person", "1"}, {"person", "2"});  // no cycle in LIKES

    assert(graph.hasCycle());
    assert(graph.hasCycle("KNOWS"));
    assert(!graph.hasCycle("LIKES"));
}

TEST(has_cycle_deep_chain_iterative) {
    // Deep chain: recursive DFS would overflow the stack; iterative must not
    ISONGraph graph("test");
    const int N = 30000;
    for (int i = 0; i < N; ++i) {
        graph.addNode("n", std::to_string(i));
    }
    for (int i = 0; i + 1 < N; ++i) {
        graph.addEdge("NEXT", {"n", std::to_string(i)}, {"n", std::to_string(i + 1)});
    }
    assert(!graph.hasCycle());

    graph.addEdge("NEXT", {"n", std::to_string(N - 1)}, {"n", "0"});
    assert(graph.hasCycle());
}

TEST(all_paths_deep_chain_iterative) {
    // Deep single path: recursive DFS would overflow the stack; iterative must not
    ISONGraph graph("test");
    const int N = 30000;
    for (int i = 0; i < N; ++i) {
        graph.addNode("n", std::to_string(i));
    }
    for (int i = 0; i + 1 < N; ++i) {
        graph.addEdge("NEXT", {"n", std::to_string(i)}, {"n", std::to_string(i + 1)});
    }

    auto paths = graph.allPaths({"n", "0"}, {"n", std::to_string(N - 1)}, "NEXT", N);
    assert(paths.size() == 1);
    assert(paths[0].length() == static_cast<size_t>(N - 1));
}

TEST(connected_components) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addNode("person", "4");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "3"}, {"person", "4"});

    auto components = graph.connectedComponents();
    assert(components.size() == 2);
}

TEST(all_paths) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "3"});

    auto paths = graph.allPaths({"person", "1"}, {"person", "3"});
    assert(paths.size() == 2);  // Direct path and via person 2
}

TEST(get_edge) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"}, {{"since", "2020"}});

    auto edge = graph.getEdge("KNOWS", {"person", "1"}, {"person", "2"});
    assert(edge.relType == "KNOWS");
    assert(ison_graph::valueToText(edge.properties.at("since")) == "2020");
}

// =============================================================================
// Pattern Query Tests
// =============================================================================

TEST(query_pattern) {
    ISONGraph graph("test");
    graph.addNode("person", "1");
    graph.addNode("person", "2");
    graph.addNode("person", "3");
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});
    graph.addEdge("KNOWS", {"person", "2"}, {"person", "3"});

    auto result = graph.query(":person:1 -[:KNOWS]-> *");
    assert(result.size() == 1);
    assert(result[0].id == "2");

    auto result2 = graph.query(":person:1 -[:KNOWS*2]-> *");
    assert(result2.size() == 1);
    assert(result2[0].id == "3");
}

// =============================================================================
// Fluent API Start Test
// =============================================================================

TEST(start_method) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}});
    graph.addNode("person", "2", {{"name", "Bob"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    auto result = graph.start({"person", "1"})
        .hop("KNOWS")
        .collect();

    assert(result.size() == 1);
    assert(result[0].id == "2");
}

TEST(collect_nodes) {
    ISONGraph graph("test");
    graph.addNode("person", "1", {{"name", "Alice"}});
    graph.addNode("person", "2", {{"name", "Bob"}});
    graph.addEdge("KNOWS", {"person", "1"}, {"person", "2"});

    auto nodes = graph.start({"person", "1"})
        .hop("KNOWS")
        .collectNodes();

    assert(nodes.size() == 1);
    assert(ison_graph::valueToText(nodes[0].properties.at("name")) == "Bob");
}

// =============================================================================
// Canonical Serialization
//
// toIson()/toIsonl() must be byte-identical for the same logical graph
// regardless of insertion order (node type blocks, node rows, edge type
// blocks, and edge rows are all sorted, ordinal string comparison). The
// golden fixture below is shared verbatim across every ISONGraph language
// port's test suite (Python, JS, TS, Rust, C++, C#) as the cross-language
// byte-identity contract - if it changes here, it must change everywhere.
// =============================================================================

static const std::string CANONICAL_GOLDEN_ISON =
    "edges.KNOWS\n"
    "since source target weight\n"
    "\"2020\" :person:1 :person:2 1.75\n"
    "\"2021\" :person:10 :person:1 0.5\n"
    "\n"
    "edges.WORKS_AT\n"
    "role source target\n"
    "\"Lead Engineer\" :person:1 :company:acme\n"
    "\n"
    "edges.WORKS_ON\n"
    "hours source target\n"
    "3 :person:10 :project:p1\n"
    "5 :person:2 :project:p1\n"
    "\n"
    "nodes.company\n"
    "id listed name staff\n"
    "acme false \"Acme Corp\" 42\n"
    "\n"
    "nodes.person\n"
    "id active age name score\n"
    "\"1\" true \"30\" Alice 9.5\n"
    "\"10\" false \"22\" Jax -2.25\n"
    "\"2\" null \"25\" Bob null\n"
    "\n"
    "nodes.project\n"
    "id budget name tag\n"
    "p1 1250 Alpha a|b";

static const std::string CANONICAL_GOLDEN_ISONL =
    "edges.KNOWS|since source target weight|\"2020\" :person:1 :person:2 1.75\n"
    "edges.KNOWS|since source target weight|\"2021\" :person:10 :person:1 0.5\n"
    "edges.WORKS_AT|role source target|\"Lead Engineer\" :person:1 :company:acme\n"
    "edges.WORKS_ON|hours source target|3 :person:10 :project:p1\n"
    "edges.WORKS_ON|hours source target|5 :person:2 :project:p1\n"
    "nodes.company|id listed name staff|acme false \"Acme Corp\" 42\n"
    "nodes.person|id active age name score|\"1\" true \"30\" Alice 9.5\n"
    "nodes.person|id active age name score|\"10\" false \"22\" Jax -2.25\n"
    "nodes.person|id active age name score|\"2\" null \"25\" Bob null\n"
    "nodes.project|id budget name tag|p1 1250 Alpha \"a\\|b\"";

static ISONGraph buildCanonicalFixture(int order) {
    ISONGraph g("fixture");
    // Mixed types on purpose: the string ids and ages pin that a value which
    // would reparse as a number stays quoted, the int, float and bool pin that
    // a real number does not. No integral float - JavaScript cannot originate
    // one, so a shared fixture must not ask for it.
    using V = ison::Value;
    std::vector<std::tuple<std::string, std::string, Properties>> nodes = {
        {"company", "acme", {{"name", V(std::string("Acme Corp"))}, {"staff", V(int64_t(42))}, {"listed", V(false)}}},
        {"person", "1", {{"name", V(std::string("Alice"))}, {"age", V(std::string("30"))}, {"score", V(9.5)}, {"active", V(true)}}},
        {"person", "10", {{"name", V(std::string("Jax"))}, {"age", V(std::string("22"))}, {"score", V(-2.25)}, {"active", V(false)}}},
        {"person", "2", {{"name", V(std::string("Bob"))}, {"age", V(std::string("25"))}}},
        {"project", "p1", {{"name", V(std::string("Alpha"))}, {"tag", V(std::string("a|b"))}, {"budget", V(int64_t(1250))}}},
    };
    std::vector<std::tuple<std::string, NodeRef, NodeRef, Properties>> edges = {
        {"KNOWS", {"person", "10"}, {"person", "1"}, {{"since", V(std::string("2021"))}, {"weight", V(0.5)}}},
        {"KNOWS", {"person", "1"}, {"person", "2"}, {{"since", V(std::string("2020"))}, {"weight", V(1.75)}}},
        {"WORKS_AT", {"person", "1"}, {"company", "acme"}, {{"role", V(std::string("Lead Engineer"))}}},
        {"WORKS_ON", {"person", "2"}, {"project", "p1"}, {{"hours", V(int64_t(5))}}},
        {"WORKS_ON", {"person", "10"}, {"project", "p1"}, {{"hours", V(int64_t(3))}}},
    };
    if (order != 0) {
        std::reverse(nodes.begin(), nodes.end());
        std::reverse(edges.begin(), edges.end());
    }
    for (const auto& [t, i, props] : nodes) g.addNode(t, i, props);
    for (const auto& [rel, s, t, props] : edges) g.addEdge(rel, s, t, props);
    return g;
}

TEST(to_ison_independent_of_insertion_order) {
    assert(buildCanonicalFixture(0).toIson() == buildCanonicalFixture(1).toIson());
}

TEST(to_isonl_independent_of_insertion_order) {
    assert(buildCanonicalFixture(0).toIsonl() == buildCanonicalFixture(1).toIsonl());
}

TEST(to_ison_matches_golden_fixture) {
    assert(buildCanonicalFixture(0).toIson() == CANONICAL_GOLDEN_ISON);
    assert(buildCanonicalFixture(1).toIson() == CANONICAL_GOLDEN_ISON);
}

TEST(to_isonl_matches_golden_fixture) {
    assert(buildCanonicalFixture(0).toIsonl() == CANONICAL_GOLDEN_ISONL);
    assert(buildCanonicalFixture(1).toIsonl() == CANONICAL_GOLDEN_ISONL);
}

TEST(ordinal_not_numeric_sort) {
    // "1" < "10" < "2" ordinally.
    std::string ison = buildCanonicalFixture(0).toIson();
    size_t start = ison.find("nodes.person\n") + std::string("nodes.person\n").size();
    size_t end = ison.find("\n\n", start);
    std::string personBlock = ison.substr(start, end - start);
    std::istringstream iss(personBlock);
    std::string line;
    std::vector<std::string> ids;
    std::getline(iss, line); // skip "id age name" header
    while (std::getline(iss, line)) {
        // Ids are quoted because the fixture uses string ids - the canonical
        // writer quotes a string that would otherwise reparse as a number, so
        // the round trip stays lossless. Strip that to read the order.
        std::string id = line.substr(0, line.find(' '));
        if (id.size() >= 2 && id.front() == '"' && id.back() == '"') {
            id = id.substr(1, id.size() - 2);
        }
        ids.push_back(id);
    }
    assert(ids.size() == 3);
    assert(ids[0] == "1");
    assert(ids[1] == "10");
    assert(ids[2] == "2");
}

TEST(roundtrip_preserves_canonical_form) {
    ISONGraph g = buildCanonicalFixture(0);
    ISONGraph reloaded = ISONGraph::fromIson(g.toIson());
    assert(reloaded.toIson() == g.toIson());
}


// =============================================================================
// Identity contract: directedness survives dump -> load, a Python MultiGraph
// document is refused rather than silently flattened, and a value the wire
// format cannot spell is refused before it enters the graph.
// UNDIRECTED_FIXTURE is the exact bytes the Python port writes for the same
// graph (string ids, so every port can represent it).
// =============================================================================

static const char* UNDIRECTED_FIXTURE =
    "edges.R\nsource target w\n:p:1 :p:2 1\n:p:2 :p:1 1\n\n"
    "meta.graph\ndirected\nfalse\n\n"
    "nodes.p\nid name\n\"1\" A\n\"2\" null";

static ISONGraph buildUndirected() {
    ISONGraph g("u", false);
    g.addNode("p", "1", {{"name", ison::Value("A")}});
    g.addNode("p", "2");
    g.addEdge("R", {"p", "1"}, {"p", "2"}, {{"w", ison::Value(1)}});
    return g;
}

TEST(undirected_writes_meta_and_matches_python_bytes) {
    assert(buildUndirected().toIson() == UNDIRECTED_FIXTURE);
}

TEST(directed_output_has_no_meta_block) {
    assert(buildCanonicalFixture(0).toIson().find("meta.graph") == std::string::npos);
    assert(buildCanonicalFixture(0).toIsonl().find("meta.graph") == std::string::npos);
}

TEST(undirected_roundtrip) {
    ISONGraph g = buildUndirected();
    ISONGraph r = ISONGraph::fromIson(g.toIson());
    assert(!r.directed);
    assert(r.edgeCount() == g.edgeCount());
    assert(r.hasEdge("R", {"p", "1"}, {"p", "2"}));
    assert(r.hasEdge("R", {"p", "2"}, {"p", "1"}));
    assert(r.toIson() == g.toIson());

    ISONGraph rl = ISONGraph::fromIsonl(g.toIsonl());
    assert(!rl.directed);
    assert(rl.toIsonl() == g.toIsonl());
}

TEST(directed_duplicate_row_still_throws) {
    bool thrown = false;
    try {
        ISONGraph::fromIson("edges.R\nsource target\n:p:1 :p:2\n:p:1 :p:2\n\nnodes.p\nid\n\"1\"\n\"2\"");
    } catch (const DuplicateEdgeError&) {
        thrown = true;
    }
    assert(thrown);
}

TEST(explicit_directed_true_is_honoured) {
    assert(ISONGraph::fromIson("meta.graph\ndirected\ntrue\n\nnodes.p\nid\n\"1\"").directed);
}

TEST(multigraph_document_is_refused) {
    bool refused = false;
    try {
        ISONGraph::fromIson("meta.graph\ndirected format version\ntrue ison-graph-multigraph-v1 1\n\nnodes.p\nid\n\"1\"");
    } catch (const GraphError& e) {
        refused = std::string(e.what()).find("MultiGraph") != std::string::npos;
    }
    assert(refused);
}

TEST(non_boolean_directed_is_refused_not_ignored) {
    const char* bad[] = {"\"false\"", "\"true\"", "0", "1", "\"no\"", "null"};
    for (const char* b : bad) {
        const std::string text = std::string("edges.R\nsource target\n:p:1 :p:2\n\nmeta.graph\ndirected\n") +
                                 b + "\n\nnodes.p\nid\n1\n2\n";
        bool refused = false;
        try {
            ISONGraph::fromIson(text);
        } catch (const GraphError& e) {
            refused = std::string(e.what()).find("meta.graph.directed") != std::string::npos;
        }
        assert(refused);
    }
}

TEST(bare_false_is_still_undirected) {
    assert(!ISONGraph::fromIson("meta.graph\ndirected\nfalse\n\nnodes.p\nid\n\"1\"").directed);
}

TEST(non_finite_float_properties_are_refused) {
    ISONGraph g("t");
    bool thrown = false;
    try { g.addNode("p", "1", {{"x", ison::Value(std::nan(""))}}); }
    catch (const std::invalid_argument&) { thrown = true; }
    assert(thrown);

    g.addNode("p", "1");
    g.addNode("p", "2");
    thrown = false;
    try { g.updateNode("p", "1", {{"x", ison::Value(static_cast<double>(INFINITY))}}); }
    catch (const std::invalid_argument&) { thrown = true; }
    assert(thrown);
    assert(g.getNode("p", "1").properties.empty());

    thrown = false;
    try { g.addEdge("R", {"p", "1"}, {"p", "2"}, {{"w", ison::Value(static_cast<double>(-INFINITY))}}); }
    catch (const std::invalid_argument&) { thrown = true; }
    assert(thrown);
    assert(g.edgeCount() == 0);

    // Finite floats are untouched.
    g.addEdge("R", {"p", "1"}, {"p", "2"}, {{"w", ison::Value(1.5)}});
}

// =============================================================================
// Main
// =============================================================================

// =============================================================================
// Structural columns (C01)
//
// A property named like a structural column used to overwrite the node's id
// (or an edge's source/target) in the written file: the document row is keyed
// by column name, while the header still listed both columns. Node "a" with
// property id = "b" was written "id id" / "b b" and came back as node "b".
// =============================================================================

template <class F>
static bool throwsInvalidArgument(F f, const std::string& mustMention = "") {
    try { f(); } catch (const std::invalid_argument& e) {
        return mustMention.empty() ||
               std::string(e.what()).find(mustMention) != std::string::npos;
    }
    return false;
}

TEST(node_property_named_id_is_refused) {
    ISONGraph g("t");
    assert(throwsInvalidArgument([&] { g.addNode("T", "a", {{"id", "b"}}); }, "'id'"));
    // Nothing was added, so there is nothing to corrupt.
    assert(g.nodeCount() == 0);
}

TEST(update_node_with_id_is_refused_and_changes_nothing) {
    ISONGraph g("t");
    g.addNode("T", "a", {{"name", "x"}});
    assert(throwsInvalidArgument([&] { g.updateNode("T", "a", {{"name", "y"}, {"id", "z"}}); }));
    // The valid half of the call must not have been applied.
    const Node& n = g.getNode("T", "a");
    assert(valueToText(n.properties.at("name")) == "x");
    assert(n.properties.count("id") == 0);
}

TEST(edge_properties_named_source_or_target_are_refused) {
    ISONGraph g("t");
    g.addNode("T", "a");
    g.addNode("T", "b");
    for (const char* name : {"source", "target"}) {
        assert(throwsInvalidArgument([&] {
            g.addEdge("KNOWS", {"T", "a"}, {"T", "b"}, {{name, "c"}});
        }, std::string("'") + name + "'"));
    }
    assert(g.edgeCount() == 0);
}

TEST(structural_names_are_only_reserved_where_they_are_columns) {
    // source/target are ordinary node properties and id is an ordinary edge
    // property: they are not columns of that block kind.
    ISONGraph g("t");
    g.addNode("T", "a", {{"source", "s"}, {"target", "t"}});
    g.addNode("T", "b");
    g.addEdge("KNOWS", {"T", "a"}, {"T", "b"}, {{"id", "e1"}, {"key", "k"}});
    std::string text = g.toIson();
    ISONGraph back = ISONGraph::fromIson(text, "t");
    assert(back.toIson() == text);
    assert(valueToText(back.getNode("T", "a").properties.at("source")) == "s");
    assert(valueToText(back.getEdges("KNOWS").at(0).properties.at("id")) == "e1");
}

TEST(properties_changed_behind_the_graphs_back_are_caught_when_writing) {
    // getNode() hands out a mutable Node, so the check at addNode is not
    // enough: writing must refuse rather than emit a corrupt file.
    ISONGraph g("t");
    g.addNode("T", "a");
    g.getNode("T", "a").properties["id"] = ison::Value("b");
    assert(throwsInvalidArgument([&] { g.toIson(); }));
    assert(throwsInvalidArgument([&] { g.toIsonl(); }));
}

TEST(duplicate_column_in_a_file_is_refused) {
    // What the old writer produced for the case above. The library cannot
    // repair it - the original id is not in the file - so it must say so
    // instead of loading node "b".
    bool threw = false;
    try { ISONGraph::fromIson("nodes.T\nid id\na b\n", "t"); }
    catch (const DuplicateColumnError& e) {
        threw = (e.block == "T" && e.column == "id");
    }
    assert(threw);

    threw = false;
    try {
        ISONGraph::fromIson(
            "nodes.T\nid\na\nb\n\nedges.KNOWS\nsource source target\n:T:a :T:a :T:b\n", "t");
    } catch (const DuplicateColumnError& e) {
        threw = (e.block == "KNOWS" && e.column == "source");
    }
    assert(threw);

    // Any duplicated column is ambiguous, not just the structural ones.
    threw = false;
    try { ISONGraph::fromIson("nodes.T\nid name name\na x y\n", "t"); }
    catch (const DuplicateColumnError& e) { threw = (e.column == "name"); }
    assert(threw);
}

TEST(duplicate_column_in_isonl_is_refused) {
    bool threw = false;
    try { ISONGraph::fromIsonl("nodes.T|id id|a b\n", "t"); }
    catch (const DuplicateColumnError& e) {
        threw = (e.block == "T" && e.column == "id");
    }
    assert(threw);
}

TEST(a_valid_graph_is_unaffected_by_the_column_checks) {
    ISONGraph g("t");
    g.addNode("T", "a");
    g.addNode("T", "b");
    g.addEdge("KNOWS", {"T", "a"}, {"T", "b"}, {{"w", 1}});
    ISONGraph a = ISONGraph::fromIson(g.toIson(), "t");
    ISONGraph b = ISONGraph::fromIsonl(g.toIsonl(), "t");
    assert(a.nodeCount() == 2 && a.edgeCount() == 1);
    assert(b.toIson() == g.toIson());
}


int main() {
    int total = 0;
    int failed = 0;

    std::cout << "\n=== ISONGraph C++ Tests ===\n\n";

    // Node tests
    RUN_TEST(add_and_get_node);
    RUN_TEST(duplicate_node);
    RUN_TEST(node_not_found);
    RUN_TEST(has_node);
    RUN_TEST(remove_node);
    RUN_TEST(update_node);
    RUN_TEST(node_count);
    RUN_TEST(node_types);

    // Edge tests
    RUN_TEST(add_and_has_edge);
    RUN_TEST(edge_to_nonexistent_node);
    RUN_TEST(duplicate_edge);
    RUN_TEST(remove_edge);
    RUN_TEST(edge_count);
    RUN_TEST(undirected_add_edge_returns_forward_edge);
    RUN_TEST(undirected_remove_edge_removes_both_directions);
    RUN_TEST(node_type_id_with_colon_rejected);
    RUN_TEST(node_type_id_with_pipe_rejected);
    RUN_TEST(edge_rel_type_with_colon_or_pipe_rejected);
    RUN_TEST(unrepresentable_identifiers_are_rejected);

    // Traversal tests
    RUN_TEST(neighbors);
    RUN_TEST(neighbors_both_directions);
    RUN_TEST(multi_hop);
    RUN_TEST(multi_hop_range);

    // Path finding tests
    RUN_TEST(shortest_path);
    RUN_TEST(no_path);
    RUN_TEST(path_exists);

    // Graph analysis tests
    RUN_TEST(degree);
    RUN_TEST(is_connected);

    // Serialization tests
    RUN_TEST(to_ison);
    RUN_TEST(to_isonl);

    // Deserialization tests
    RUN_TEST(from_ison);
    RUN_TEST(from_isonl);
    RUN_TEST(ison_roundtrip_special_values);
    RUN_TEST(isonl_roundtrip_special_values);
    RUN_TEST(from_ison_missing_id_column_throws);
    RUN_TEST(from_isonl_missing_id_column_throws);
    RUN_TEST(from_ison_edge_before_node_throws);

    // Additional analysis tests
    RUN_TEST(has_cycle);
    RUN_TEST(has_cycle_undirected_single_edge_no_false_positive);
    RUN_TEST(has_cycle_per_rel_type);
    RUN_TEST(has_cycle_deep_chain_iterative);
    RUN_TEST(all_paths_deep_chain_iterative);
    RUN_TEST(connected_components);
    RUN_TEST(all_paths);
    RUN_TEST(get_edge);

    // Pattern query tests
    RUN_TEST(query_pattern);

    // Fluent API tests
    RUN_TEST(fluent_traversal);
    RUN_TEST(fluent_count);
    RUN_TEST(fluent_filter);
    RUN_TEST(start_method);
    RUN_TEST(collect_nodes);

    // Canonical serialization tests
    RUN_TEST(to_ison_independent_of_insertion_order);
    RUN_TEST(to_isonl_independent_of_insertion_order);
    RUN_TEST(to_ison_matches_golden_fixture);
    RUN_TEST(to_isonl_matches_golden_fixture);
    RUN_TEST(ordinal_not_numeric_sort);
    RUN_TEST(roundtrip_preserves_canonical_form);

    // Identity contract
    RUN_TEST(undirected_writes_meta_and_matches_python_bytes);
    RUN_TEST(directed_output_has_no_meta_block);
    RUN_TEST(undirected_roundtrip);
    RUN_TEST(directed_duplicate_row_still_throws);
    RUN_TEST(explicit_directed_true_is_honoured);
    RUN_TEST(multigraph_document_is_refused);
    RUN_TEST(non_boolean_directed_is_refused_not_ignored);
    RUN_TEST(bare_false_is_still_undirected);
    RUN_TEST(non_finite_float_properties_are_refused);

    // Structural columns (C01)
    RUN_TEST(node_property_named_id_is_refused);
    RUN_TEST(update_node_with_id_is_refused_and_changes_nothing);
    RUN_TEST(edge_properties_named_source_or_target_are_refused);
    RUN_TEST(structural_names_are_only_reserved_where_they_are_columns);
    RUN_TEST(properties_changed_behind_the_graphs_back_are_caught_when_writing);
    RUN_TEST(duplicate_column_in_a_file_is_refused);
    RUN_TEST(duplicate_column_in_isonl_is_refused);
    RUN_TEST(a_valid_graph_is_unaffected_by_the_column_checks);

    std::cout << "\n=== Results ===\n";
    std::cout << "Total: " << total << ", Passed: " << (total - failed)
              << ", Failed: " << failed << std::endl;

    return failed > 0 ? 1 : 0;
}
