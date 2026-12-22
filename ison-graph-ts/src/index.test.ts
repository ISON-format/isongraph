/**
 * Tests for ison-graph-ts
 */

import { describe, it, expect, beforeEach } from 'vitest';
import {
  ISONGraph,
  Node,
  Edge,
  Path,
  Direction,
  NodeRef,
  GraphTraversal,
  GraphError,
  NodeNotFoundError,
  EdgeNotFoundError,
  DuplicateNodeError,
  DuplicateEdgeError,
  InvalidIdentifierError,
  InvalidPropertyValueError,
  InvalidPropertyNameError,
  DuplicateColumnError,
  type Properties,
} from './index';

describe('ISONGraph', () => {
  let graph: ISONGraph;

  beforeEach(() => {
    graph = new ISONGraph('test');
  });

  describe('Node Operations', () => {
    it('should add and get nodes', () => {
      const node = graph.addNode('person', 1, { name: 'Alice', age: 30 });
      expect(node.type).toBe('person');
      expect(node.id).toBe(1);
      expect(node.properties.name).toBe('Alice');

      const retrieved = graph.getNode('person', 1);
      expect(retrieved).toBe(node);
    });

    it('should throw on duplicate node', () => {
      graph.addNode('person', 1);
      expect(() => graph.addNode('person', 1)).toThrow(DuplicateNodeError);
    });

    it('should throw on getting non-existent node', () => {
      expect(() => graph.getNode('person', 999)).toThrow(NodeNotFoundError);
    });

    it('should check if node exists', () => {
      graph.addNode('person', 1);
      expect(graph.hasNode('person', 1)).toBe(true);
      expect(graph.hasNode('person', 999)).toBe(false);
    });

    it('should remove node and its edges', () => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);

      graph.removeNode('person', 1);
      expect(graph.hasNode('person', 1)).toBe(false);
      expect(graph.edgeCount()).toBe(0);
    });

    it('should update node properties', () => {
      graph.addNode('person', 1, { name: 'Alice' });
      graph.updateNode('person', 1, { age: 31 });

      const node = graph.getNode('person', 1);
      expect(node.properties.name).toBe('Alice');
      expect(node.properties.age).toBe(31);
    });

    it('should count nodes', () => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);
      graph.addNode('company', 100);

      expect(graph.nodeCount()).toBe(3);
      expect(graph.nodeCount('person')).toBe(2);
      expect(graph.nodeCount('company')).toBe(1);
    });

    it('should iterate nodes', () => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);

      const nodes = Array.from(graph.nodes('person'));
      expect(nodes.length).toBe(2);
    });

    it('should get node types', () => {
      graph.addNode('person', 1);
      graph.addNode('company', 100);

      const types = graph.nodeTypes();
      expect(types).toContain('person');
      expect(types).toContain('company');
    });
  });

  describe('Edge Operations', () => {
    beforeEach(() => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);
      graph.addNode('person', 3);
      graph.addNode('company', 100);
    });

    it('should add and get edges', () => {
      const edge = graph.addEdge('KNOWS', ['person', 1], ['person', 2], { since: 2020 });
      expect(edge.relType).toBe('KNOWS');
      expect(edge.source).toEqual(['person', 1]);
      expect(edge.target).toEqual(['person', 2]);
      expect(edge.properties.since).toBe(2020);

      const retrieved = graph.getEdge('KNOWS', ['person', 1], ['person', 2]);
      expect(retrieved.relType).toBe('KNOWS');
    });

    it('should throw on edge to non-existent node', () => {
      expect(() => graph.addEdge('KNOWS', ['person', 1], ['person', 999])).toThrow(NodeNotFoundError);
    });

    it('should throw on duplicate edge', () => {
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      expect(() => graph.addEdge('KNOWS', ['person', 1], ['person', 2])).toThrow(DuplicateEdgeError);
    });

    it('should check if edge exists', () => {
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      expect(graph.hasEdge('KNOWS', ['person', 1], ['person', 2])).toBe(true);
      expect(graph.hasEdge('KNOWS', ['person', 1], ['person', 3])).toBe(false);
    });

    it('should remove edge', () => {
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.removeEdge('KNOWS', ['person', 1], ['person', 2]);
      expect(graph.hasEdge('KNOWS', ['person', 1], ['person', 2])).toBe(false);
    });

    it('should count edges', () => {
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);
      graph.addEdge('WORKS_AT', ['person', 1], ['company', 100]);

      expect(graph.edgeCount()).toBe(3);
      expect(graph.edgeCount('KNOWS')).toBe(2);
    });

    it('should iterate edges', () => {
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);

      const edges = Array.from(graph.edges('KNOWS'));
      expect(edges.length).toBe(2);
    });

    it('should get edge types', () => {
      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('WORKS_AT', ['person', 1], ['company', 100]);

      const types = graph.edgeTypes();
      expect(types).toContain('KNOWS');
      expect(types).toContain('WORKS_AT');
    });
  });

  describe('Traversal', () => {
    beforeEach(() => {
      // Create a small social network
      graph.addNode('person', 1, { name: 'Alice' });
      graph.addNode('person', 2, { name: 'Bob' });
      graph.addNode('person', 3, { name: 'Charlie' });
      graph.addNode('person', 4, { name: 'Diana' });
      graph.addNode('company', 100, { name: 'TechCorp' });

      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);
      graph.addEdge('KNOWS', ['person', 3], ['person', 4]);
      graph.addEdge('WORKS_AT', ['person', 1], ['company', 100]);
      graph.addEdge('WORKS_AT', ['person', 2], ['company', 100]);
    });

    it('should get neighbors', () => {
      const friends = graph.neighbors(['person', 1], 'KNOWS');
      expect(friends.length).toBe(1);
      expect(friends[0]).toEqual(['person', 2]);
    });

    it('should get neighbors in both directions', () => {
      const connections = graph.neighbors(['person', 2], 'KNOWS', Direction.BOTH);
      expect(connections.length).toBe(2);
    });

    it('should get incoming neighbors', () => {
      const whoKnowsMe = graph.neighbors(['person', 2], 'KNOWS', Direction.IN);
      expect(whoKnowsMe.length).toBe(1);
      expect(whoKnowsMe[0]).toEqual(['person', 1]);
    });

    it('should multi-hop traverse', () => {
      const twoHops = graph.multiHop(['person', 1], 'KNOWS', 2);
      expect(twoHops.length).toBe(1);
      expect(twoHops[0]).toEqual(['person', 3]);
    });

    it('should multi-hop range traverse', () => {
      const oneToThreeHops = graph.multiHopRange(['person', 1], 'KNOWS', 1, 3);
      expect(oneToThreeHops.length).toBe(3);
    });

    it('should traverse pattern', () => {
      const companies = graph.traverse(
        ['person', 1],
        [['KNOWS', Direction.OUT], ['WORKS_AT', Direction.OUT]]
      );
      expect(companies.length).toBe(1);
      expect(companies[0]).toEqual(['company', 100]);
    });
  });

  describe('Path Finding', () => {
    beforeEach(() => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);
      graph.addNode('person', 3);
      graph.addNode('person', 4);

      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);
      graph.addEdge('KNOWS', ['person', 3], ['person', 4]);
    });

    it('should find shortest path', () => {
      const path = graph.shortestPath(['person', 1], ['person', 3], 'KNOWS');
      expect(path).not.toBeNull();
      expect(path!.length).toBe(2);
      expect(path!.nodes.length).toBe(3);
    });

    it('should return null when no path exists', () => {
      graph.addNode('person', 5);
      const path = graph.shortestPath(['person', 1], ['person', 5]);
      expect(path).toBeNull();
    });

    it('should find all paths', () => {
      // Add alternative path
      graph.addEdge('KNOWS', ['person', 1], ['person', 3]);

      const paths = graph.allPaths(['person', 1], ['person', 3], 'KNOWS');
      expect(paths.length).toBe(2);
    });

    it('should check path existence', () => {
      expect(graph.pathExists(['person', 1], ['person', 4])).toBe(true);
      graph.addNode('person', 5);
      expect(graph.pathExists(['person', 1], ['person', 5])).toBe(false);
    });

    it('should respect maxHops boundary in shortestPath', () => {
      // maxHops=1 must not return a 2-hop path
      expect(graph.shortestPath(['person', 1], ['person', 3], 'KNOWS', 1)).toBeNull();

      const path = graph.shortestPath(['person', 1], ['person', 3], 'KNOWS', 2);
      expect(path).not.toBeNull();
      expect(path!.length).toBe(2);
    });
  });

  describe('Graph Analysis', () => {
    beforeEach(() => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);
      graph.addNode('person', 3);

      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);
    });

    it('should calculate degree', () => {
      expect(graph.outDegree(['person', 1])).toBe(1);
      expect(graph.inDegree(['person', 2])).toBe(1);
      expect(graph.outDegree(['person', 2])).toBe(1);
    });

    it('should check if connected', () => {
      expect(graph.isConnected()).toBe(true);

      graph.addNode('person', 4);
      expect(graph.isConnected()).toBe(false);
    });

    it('should detect cycles', () => {
      expect(graph.hasCycle()).toBe(false);

      graph.addEdge('KNOWS', ['person', 3], ['person', 1]);
      expect(graph.hasCycle()).toBe(true);
    });

    it('should find connected components', () => {
      graph.addNode('person', 4);
      graph.addNode('person', 5);
      graph.addEdge('KNOWS', ['person', 4], ['person', 5]);

      const components = graph.connectedComponents();
      expect(components.length).toBe(2);
    });
  });

  describe('Serialization', () => {
    beforeEach(() => {
      graph.addNode('person', 1, { name: 'Alice' });
      graph.addNode('person', 2, { name: 'Bob' });
      graph.addNode('company', 100, { name: 'TechCorp' });

      graph.addEdge('KNOWS', ['person', 1], ['person', 2], { since: 2020 });
      graph.addEdge('WORKS_AT', ['person', 1], ['company', 100]);
    });

    it('should serialize to ISON', () => {
      const ison = graph.toIson();
      expect(ison).toContain('nodes.person');
      expect(ison).toContain('edges.KNOWS');
      expect(ison).toContain('Alice');
    });

    it('should serialize to ISONL', () => {
      const isonl = graph.toIsonl();
      expect(isonl).toContain('nodes.person|');
      expect(isonl).toContain('edges.KNOWS|');
    });

    it('should parse from ISON', () => {
      const ison = graph.toIson();
      const parsed = ISONGraph.fromIson(ison);

      expect(parsed.nodeCount()).toBe(graph.nodeCount());
      expect(parsed.edgeCount()).toBe(graph.edgeCount());
    });

    it('should roundtrip ISONL', () => {
      const isonl = graph.toIsonl();
      const parsed = ISONGraph.fromIsonl(isonl);

      expect(parsed.nodeCount()).toBe(graph.nodeCount());
      expect(parsed.edgeCount()).toBe(graph.edgeCount());
    });

    it('should round-trip special string values through ISON', () => {
      const g = new ISONGraph();
      g.addNode('doc', 1, {
        spaced: 'hello world',
        piped: 'a|b',
        multiline: 'line1\nline2',
        empty: ''
      });

      const parsed = ISONGraph.fromIson(g.toIson());
      expect(parsed.getNode('doc', 1).properties).toEqual({
        spaced: 'hello world',
        piped: 'a|b',
        multiline: 'line1\nline2',
        empty: ''
      });
    });

    it('should round-trip special string values through ISONL', () => {
      const g = new ISONGraph();
      g.addNode('doc', 1, {
        spaced: 'hello world',
        piped: 'a|b',
        multiline: 'line1\nline2',
        empty: ''
      });

      const parsed = ISONGraph.fromIsonl(g.toIsonl());
      expect(parsed.getNode('doc', 1).properties).toEqual({
        spaced: 'hello world',
        piped: 'a|b',
        multiline: 'line1\nline2',
        empty: ''
      });
    });

    it('should convert Reference node properties to [type, id] tuples', () => {
      const ison = 'nodes.person\nid name manager\n1 Alice :person:2\n2 Bob null';
      const parsed = ISONGraph.fromIson(ison);

      expect(parsed.getNode('person', 1).properties.manager).toEqual(['person', '2']);
      expect(parsed.getNode('person', 2).properties.manager).toBeNull();
    });
  });

  describe('Fluent API', () => {
    beforeEach(() => {
      graph.addNode('person', 1, { name: 'Alice' });
      graph.addNode('person', 2, { name: 'Bob' });
      graph.addNode('person', 3, { name: 'Charlie' });
      graph.addNode('company', 100, { name: 'TechCorp' });

      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);
      graph.addEdge('WORKS_AT', ['person', 2], ['company', 100]);
    });

    it('should traverse with fluent API', () => {
      const result = graph.start(['person', 1])
        .hop('KNOWS')
        .hop('WORKS_AT')
        .collect();

      expect(result.length).toBe(1);
      expect(result[0]).toEqual(['company', 100]);
    });

    it('should filter with fluent API', () => {
      const result = graph.start(['person', 1])
        .hop('KNOWS')
        .filter(n => n.properties.name === 'Bob')
        .collect();

      expect(result.length).toBe(1);
    });

    it('should count with fluent API', () => {
      const count = graph.start(['person', 1])
        .hops(2, 'KNOWS')
        .count();

      expect(count).toBe(1);
    });

    it('should collect nodes with fluent API', () => {
      const nodes = graph.start(['person', 1])
        .hop('KNOWS')
        .collectNodes();

      expect(nodes.length).toBe(1);
      expect(nodes[0].properties.name).toBe('Bob');
    });
  });

  describe('Undirected Graphs', () => {
    it('should remove both directions of an undirected edge', () => {
      const g = new ISONGraph('undirected', false);
      g.addNode('person', 1);
      g.addNode('person', 2);
      g.addEdge('KNOWS', ['person', 1], ['person', 2]);

      expect(g.hasEdge('KNOWS', ['person', 1], ['person', 2])).toBe(true);
      expect(g.hasEdge('KNOWS', ['person', 2], ['person', 1])).toBe(true);

      g.removeEdge('KNOWS', ['person', 1], ['person', 2]);

      expect(g.hasEdge('KNOWS', ['person', 1], ['person', 2])).toBe(false);
      expect(g.hasEdge('KNOWS', ['person', 2], ['person', 1])).toBe(false);
      expect(g.edgeCount()).toBe(0);
      expect(Array.from(g.edges()).length).toBe(0);
    });

    it('should not report a cycle for a single undirected edge', () => {
      const g = new ISONGraph('undirected', false);
      g.addNode('person', 1);
      g.addNode('person', 2);
      g.addEdge('KNOWS', ['person', 1], ['person', 2]);

      expect(g.hasCycle()).toBe(false);
    });

    it('should not report a cycle for an undirected chain', () => {
      const g = new ISONGraph('undirected', false);
      g.addNode('person', 1);
      g.addNode('person', 2);
      g.addNode('person', 3);
      g.addEdge('KNOWS', ['person', 1], ['person', 2]);
      g.addEdge('KNOWS', ['person', 2], ['person', 3]);

      expect(g.hasCycle()).toBe(false);
    });

    it('should detect a real cycle in an undirected graph', () => {
      const g = new ISONGraph('undirected', false);
      g.addNode('person', 1);
      g.addNode('person', 2);
      g.addNode('person', 3);
      g.addEdge('KNOWS', ['person', 1], ['person', 2]);
      g.addEdge('KNOWS', ['person', 2], ['person', 3]);
      g.addEdge('KNOWS', ['person', 3], ['person', 1]);

      expect(g.hasCycle()).toBe(true);
    });
  });

  describe('Query Pattern', () => {
    beforeEach(() => {
      graph.addNode('person', 1);
      graph.addNode('person', 2);
      graph.addNode('person', 3);
      graph.addNode('person', 4);

      graph.addEdge('KNOWS', ['person', 1], ['person', 2]);
      graph.addEdge('KNOWS', ['person', 2], ['person', 3]);
      graph.addEdge('KNOWS', ['person', 3], ['person', 4]);
    });

    it('should execute simple query', () => {
      const result = graph.query(':person:1 -[:KNOWS]-> *');
      expect(result.length).toBe(1);
    });

    it('should execute N-hop query', () => {
      const result = graph.query(':person:1 -[:KNOWS*2]-> *');
      expect(result.length).toBe(1);
      expect(result[0]).toEqual(['person', 3]);
    });

    it('should execute range query', () => {
      const result = graph.query(':person:1 -[:KNOWS*1..3]-> *');
      expect(result.length).toBe(3);
    });
  });
});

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

const CANONICAL_GOLDEN_ISON =
  "edges.KNOWS\n" +
  "since source target weight\n" +
  "\"2020\" :person:1 :person:2 1.75\n" +
  "\"2021\" :person:10 :person:1 0.5\n" +
  "\n" +
  "edges.WORKS_AT\n" +
  "role source target\n" +
  "\"Lead Engineer\" :person:1 :company:acme\n" +
  "\n" +
  "edges.WORKS_ON\n" +
  "hours source target\n" +
  "3 :person:10 :project:p1\n" +
  "5 :person:2 :project:p1\n" +
  "\n" +
  "nodes.company\n" +
  "id listed name staff\n" +
  "acme false \"Acme Corp\" 42\n" +
  "\n" +
  "nodes.person\n" +
  "id active age name score\n" +
  "\"1\" true \"30\" Alice 9.5\n" +
  "\"10\" false \"22\" Jax -2.25\n" +
  "\"2\" null \"25\" Bob null\n" +
  "\n" +
  "nodes.project\n" +
  "id budget name tag\n" +
  "p1 1250 Alpha a|b";

const CANONICAL_GOLDEN_ISONL =
  "edges.KNOWS|since source target weight|\"2020\" :person:1 :person:2 1.75\n" +
  "edges.KNOWS|since source target weight|\"2021\" :person:10 :person:1 0.5\n" +
  "edges.WORKS_AT|role source target|\"Lead Engineer\" :person:1 :company:acme\n" +
  "edges.WORKS_ON|hours source target|3 :person:10 :project:p1\n" +
  "edges.WORKS_ON|hours source target|5 :person:2 :project:p1\n" +
  "nodes.company|id listed name staff|acme false \"Acme Corp\" 42\n" +
  "nodes.person|id active age name score|\"1\" true \"30\" Alice 9.5\n" +
  "nodes.person|id active age name score|\"10\" false \"22\" Jax -2.25\n" +
  "nodes.person|id active age name score|\"2\" null \"25\" Bob null\n" +
  "nodes.project|id budget name tag|p1 1250 Alpha \"a\\|b\"";

function buildCanonicalFixture(order: number): ISONGraph {
  const g = new ISONGraph('fixture');
  // Record<string, string> here encoded the assumption that properties are
  // strings. They are not: the shared fixture mixes int, float, bool and
  // string so the ports have to agree on more than quoting.
  const nodes: Array<[string, string, Properties]> = [
    ['company', 'acme', { name: 'Acme Corp', staff: 42, listed: false }],
    ['person', '1', { name: 'Alice', age: '30', score: 9.5, active: true }],
    ['person', '10', { name: 'Jax', age: '22', score: -2.25, active: false }],
    ['person', '2', { name: 'Bob', age: '25' }],
    ['project', 'p1', { name: 'Alpha', tag: 'a|b', budget: 1250 }],
  ];
  const edges: Array<[string, [string, string], [string, string], Properties]> = [
    ['KNOWS', ['person', '10'], ['person', '1'], { since: '2021', weight: 0.5 }],
    ['KNOWS', ['person', '1'], ['person', '2'], { since: '2020', weight: 1.75 }],
    ['WORKS_AT', ['person', '1'], ['company', 'acme'], { role: 'Lead Engineer' }],
    ['WORKS_ON', ['person', '2'], ['project', 'p1'], { hours: 5 }],
    ['WORKS_ON', ['person', '10'], ['project', 'p1'], { hours: 3 }],
  ];
  const seqN = order === 0 ? nodes : [...nodes].reverse();
  const seqE = order === 0 ? edges : [...edges].reverse();
  for (const [t, i, props] of seqN) g.addNode(t, i, props);
  for (const [rel, s, t, props] of seqE) g.addEdge(rel, s, t, props);
  return g;
}

// =============================================================================
// Identifier Validation
//
// ':' and '|' are structurally significant to the wire format ('type:id'
// references, ISONL columns); allowing them in a node type, node id, or
// relationship type builds a graph that throws on toIson()/toIsonl()
// round-trip instead of failing loudly at construction.
// =============================================================================

describe('Identifier Validation', () => {
  it.each(['a:b', 'a|b', ':', '|'])('rejects %s as a node type', (bad) => {
    const g = new ISONGraph();
    expect(() => g.addNode(bad, '1')).toThrow(InvalidIdentifierError);
  });

  it.each(['a:b', 'a|b'])('rejects %s as a node id', (bad) => {
    const g = new ISONGraph();
    expect(() => g.addNode('person', bad)).toThrow(InvalidIdentifierError);
  });

  it.each(['a:b', 'a|b'])('rejects %s as a relationship type', (bad) => {
    const g = new ISONGraph();
    g.addNode('person', 1);
    g.addNode('person', 2);
    expect(() => g.addEdge(bad, ['person', 1], ['person', 2])).toThrow(InvalidIdentifierError);
  });

  // Whitespace and empty used to be accepted and then blow up on round
  // trip: ':a b:1' splits mid-reference, and an id column holding 'a b'
  // reparses as two values. Rejected at construction instead.
  it.each(['a b', 'a\tb', 'a\nb', ''])('rejects %j in a type or id', (bad) => {
    expect(() => new ISONGraph().addNode(bad, '1')).toThrow(InvalidIdentifierError);
    expect(() => new ISONGraph().addNode('p', bad)).toThrow(InvalidIdentifierError);
  });

  // ISONL cannot quote a block name, so types are stricter than ids.
  it.each(['a"b', 'a\\b'])('rejects %j in a type but allows it in an id', (bad) => {
    expect(() => new ISONGraph().addNode(bad, '1')).toThrow(InvalidIdentifierError);
    expect(() => new ISONGraph().addNode('p', bad)).not.toThrow();
  });

  it('still allows hyphens, dots, # and unicode', () => {
    const g = new ISONGraph();
    g.addNode('a-type', 'an-id-1');
    g.addNode('b.c', '#2');
    g.addNode('\u00fcber', '3');
    const edge = g.addEdge('SHARES_BORDER_WITH', ['a-type', 'an-id-1'], ['b.c', '#2']);
    expect(edge.relType).toBe('SHARES_BORDER_WITH');

    const restored = ISONGraph.fromIson(g.toIson());
    expect(restored.nodeCount()).toBe(3);
    expect(restored.edgeCount()).toBe(1);
  });
});

// =============================================================================
// Identity contract: a graph's meaning survives dump -> load unchanged. A
// node id keeps its type and sign, an undirected graph stays undirected,
// and a value the wire format cannot spell is refused before it enters the
// graph rather than changing type on reload.
// =============================================================================

describe('Identity Contract', () => {
  describe('node id domain', () => {
    it.each([1.5, -4.25, NaN, Infinity, true, false, null, undefined])(
      'rejects %s as a node id', (bad) => {
        expect(() => new ISONGraph().addNode('p', bad as any)).toThrow(InvalidIdentifierError);
      });

    it.each([-1, 0, 1, Number.MAX_SAFE_INTEGER, '-1', '007', 'x'])(
      'accepts %s as a node id', (id) => {
        const g = new ISONGraph();
        g.addNode('p', id);
        expect(g.hasNode('p', id)).toBe(true);
      });

    it.each([[1, '1'], ['1', 1], [-1, '-1'], ['-1', -1]])(
      'rejects the int/string twin of %s', (first, second) => {
        const g = new ISONGraph();
        g.addNode('p', first);
        expect(() => g.addNode('p', second)).toThrow(DuplicateNodeError);
      });
  });

  describe('negative integer ids', () => {
    const build = () => {
      const g = new ISONGraph();
      g.addNode('p', -1, { name: 'neg' });
      g.addNode('p', 2);
      g.addEdge('R', ['p', -1], ['p', 2]);
      g.addEdge('R', ['p', 2], ['p', -1]);
      return g;
    };

    it('round-trip through ISON', () => {
      const restored = ISONGraph.fromIson(build().toIson());
      expect(restored.hasNode('p', -1)).toBe(true);
      expect(restored.hasNode('p', '-1')).toBe(false);
      expect(restored.hasEdge('R', ['p', -1], ['p', 2])).toBe(true);
      expect(restored.hasEdge('R', ['p', 2], ['p', -1])).toBe(true);
    });

    it('round-trip through ISONL', () => {
      const restored = ISONGraph.fromIsonl(build().toIsonl());
      expect(restored.hasEdge('R', ['p', -1], ['p', 2])).toBe(true);
    });

    it('produce stable bytes across reload', () => {
      const text = build().toIson();
      expect(ISONGraph.fromIson(text).toIson()).toBe(text);
    });

    it('keep a negative *string* id a string', () => {
      const g = new ISONGraph();
      g.addNode('p', '-1');
      g.addNode('p', 2);
      g.addEdge('R', ['p', '-1'], ['p', 2]);
      const restored = ISONGraph.fromIson(g.toIson());
      expect(restored.hasNode('p', '-1')).toBe(true);
      expect(restored.hasEdge('R', ['p', '-1'], ['p', 2])).toBe(true);
    });

    it('resolve in a query pattern', () => {
      expect(build().query(':p:-1 -[:R]-> *')).toEqual([['p', 2]]);
    });
  });

  describe('directedness', () => {
    it('leaves directed output unchanged', () => {
      const g = new ISONGraph();
      g.addNode('p', 1);
      g.addNode('p', 2);
      g.addEdge('R', ['p', 1], ['p', 2]);
      expect(g.toIson()).not.toContain('meta.graph');
      expect(g.toIsonl()).not.toContain('meta.graph');
    });

    it('reloads an undirected graph as undirected', () => {
      const g = new ISONGraph('u', false);
      g.addNode('p', 1);
      g.addNode('p', 2);
      g.addEdge('R', ['p', 1], ['p', 2], { w: 1 });

      const text = g.toIson();
      expect(text).toContain('meta.graph');
      const restored = ISONGraph.fromIson(text);
      expect(restored.directed).toBe(false);
      expect(restored.edgeCount()).toBe(g.edgeCount());
      expect(restored.hasEdge('R', ['p', 1], ['p', 2])).toBe(true);
      expect(restored.hasEdge('R', ['p', 2], ['p', 1])).toBe(true);
      expect(restored.getEdge('R', ['p', 2], ['p', 1]).properties).toEqual({ w: 1 });
    });

    it('reloads an undirected graph from ISONL', () => {
      const g = new ISONGraph('u', false);
      g.addNode('p', 1);
      g.addNode('p', 2);
      g.addEdge('R', ['p', 1], ['p', 2]);
      const restored = ISONGraph.fromIsonl(g.toIsonl());
      expect(restored.directed).toBe(false);
      expect(restored.edgeCount()).toBe(g.edgeCount());
    });

    it('produces stable undirected bytes across reload', () => {
      const g = new ISONGraph('u', false);
      g.addNode('p', 1);
      g.addNode('p', 2);
      g.addEdge('R', ['p', 1], ['p', 2]);
      const text = g.toIson();
      expect(ISONGraph.fromIson(text).toIson()).toBe(text);
    });

    it('no longer lets {A->B, B->A} collide with {A-B}', () => {
      const d = new ISONGraph('d', true);
      const u = new ISONGraph('u', false);
      for (const g of [d, u]) {
        g.addNode('p', 1);
        g.addNode('p', 2);
      }
      d.addEdge('R', ['p', 1], ['p', 2]);
      d.addEdge('R', ['p', 2], ['p', 1]);
      u.addEdge('R', ['p', 1], ['p', 2]);
      expect(d.toIson()).not.toBe(u.toIson());
    });

    it('still raises on a duplicate row in a directed graph', () => {
      const text = 'edges.R\nsource target\n:p:1 :p:2\n:p:1 :p:2\n\nnodes.p\nid\n1\n2';
      expect(() => ISONGraph.fromIson(text)).toThrow(DuplicateEdgeError);
    });

    it('honours an explicit directed=true', () => {
      expect(ISONGraph.fromIson('meta.graph\ndirected\ntrue\n\nnodes.p\nid\n1').directed).toBe(true);
    });
  });

  describe('property value domain', () => {
    it.each([NaN, Infinity, -Infinity])('rejects %s on addNode', (bad) => {
      expect(() => new ISONGraph().addNode('p', 1, { x: bad })).toThrow(InvalidPropertyValueError);
    });

    it.each([NaN, Infinity])('rejects %s on addEdge', (bad) => {
      const g = new ISONGraph();
      g.addNode('p', 1);
      g.addNode('p', 2);
      expect(() => g.addEdge('R', ['p', 1], ['p', 2], { w: bad })).toThrow(InvalidPropertyValueError);
    });

    it('rejects on updateNode and leaves the node untouched', () => {
      const g = new ISONGraph();
      g.addNode('p', 1);
      expect(() => g.updateNode('p', 1, { x: NaN })).toThrow(InvalidPropertyValueError);
      expect(g.getNode('p', 1).properties).toEqual({});
    });

    it('still round-trips finite values', () => {
      const g = new ISONGraph();
      g.addNode('p', 1, { a: 1.5, b: -0.0, c: Number.MAX_SAFE_INTEGER });
      const props = ISONGraph.fromIson(g.toIson()).getNode('p', 1).properties;
      expect(props.a).toBe(1.5);
      expect(props.c).toBe(Number.MAX_SAFE_INTEGER);
    });
  });
});

describe('Canonical Serialization', () => {
  it('toIson is independent of insertion order', () => {
    expect(buildCanonicalFixture(0).toIson()).toBe(buildCanonicalFixture(1).toIson());
  });

  it('toIsonl is independent of insertion order', () => {
    expect(buildCanonicalFixture(0).toIsonl()).toBe(buildCanonicalFixture(1).toIsonl());
  });

  it('toIson matches the shared cross-language golden fixture', () => {
    expect(buildCanonicalFixture(0).toIson()).toBe(CANONICAL_GOLDEN_ISON);
    expect(buildCanonicalFixture(1).toIson()).toBe(CANONICAL_GOLDEN_ISON);
  });

  it('toIsonl matches the shared cross-language golden fixture', () => {
    expect(buildCanonicalFixture(0).toIsonl()).toBe(CANONICAL_GOLDEN_ISONL);
    expect(buildCanonicalFixture(1).toIsonl()).toBe(CANONICAL_GOLDEN_ISONL);
  });

  it('sorts ids ordinally, not numerically ("1" < "10" < "2")', () => {
    const ison = buildCanonicalFixture(0).toIson();
    const personBlock = ison.split('nodes.person\n')[1].split('\n\n')[0];
    // Ids are quoted because the fixture uses string ids - the canonical
    // writer quotes a string that would otherwise reparse as a number,
    // so the round trip stays lossless. Strip that to read the order.
    const ids = personBlock.split('\n').slice(1)
      .map(line => line.split(' ')[0].replace(/^"|"$/g, ''));
    expect(ids).toEqual(['1', '10', '2']);
  });

  it('round-trip preserves canonical form', () => {
    const g = buildCanonicalFixture(0);
    const reloaded = ISONGraph.fromIson(g.toIson());
    expect(reloaded.toIson()).toBe(g.toIson());
  });
});

describe('Node', () => {
  it('should create node with properties', () => {
    const node = new Node('person', 1, { name: 'Alice' });
    expect(node.type).toBe('person');
    expect(node.id).toBe(1);
    expect(node.ref).toEqual(['person', 1]);
    expect(node.toIsonRef()).toBe(':person:1');
  });
});

describe('Edge', () => {
  it('should create edge with properties', () => {
    const edge = new Edge('KNOWS', ['person', 1], ['person', 2], { since: 2020 });
    expect(edge.relType).toBe('KNOWS');
    expect(edge.source).toEqual(['person', 1]);
    expect(edge.target).toEqual(['person', 2]);
  });
});

describe('Path', () => {
  it('should track path properties', () => {
    const path = new Path(
      [['person', 1], ['person', 2], ['person', 3]],
      [
        new Edge('KNOWS', ['person', 1], ['person', 2]),
        new Edge('KNOWS', ['person', 2], ['person', 3])
      ]
    );

    expect(path.length).toBe(2);
    expect(path.start).toEqual(['person', 1]);
    expect(path.end).toEqual(['person', 3]);
  });
});


describe('meta.graph is validated, not coerced', () => {
  const doc = (directed: string) =>
    `edges.R\nsource target\n:p:1 :p:2\n\nmeta.graph\ndirected\n${directed}\n\nnodes.p\nid\n1\n2\n`;

  it('refuses an ison-graph-multigraph-v1 document and names the format', () => {
    const text =
      'edges.R\nkey source target\n0 :p:1 :p:1\n\n' +
      'meta.graph\ndirected format version\ntrue ison-graph-multigraph-v1 1\n\n' +
      'nodes.p\nid\n1\n';
    expect(() => ISONGraph.fromIson(text)).toThrow(GraphError);
    expect(() => ISONGraph.fromIson(text)).toThrow(/ison-graph-multigraph-v1/);
    expect(() => ISONGraph.fromIsonl(
      'meta.graph|directed format version|true ison-graph-multigraph-v1 1\nnodes.p|id|1'
    )).toThrow(/ison-graph-multigraph-v1/);
  });

  it('still loads a meta.graph block with another format value', () => {
    const g = ISONGraph.fromIson('meta.graph\nformat\nsomething-else\n\nnodes.p\nid\n1\n');
    expect(g.nodeCount()).toBe(1);
  });

  it('reads bare true and false', () => {
    expect(ISONGraph.fromIson(doc('true')).directed).toBe(true);
    expect(ISONGraph.fromIson(doc('false')).directed).toBe(false);
  });

  it.each(['"false"', '"true"', '0', '1', '"no"', 'null'])(
    'refuses meta.graph.directed = %s instead of coercing it',
    (bad) => {
      expect(() => ISONGraph.fromIson(doc(bad))).toThrow(GraphError);
      expect(() => ISONGraph.fromIson(doc(bad))).toThrow(/meta\.graph\.directed/);
    }
  );
});

// =============================================================================
// Identity integrity (Core review C01, C03). Written test-first: these FAIL on
// 1.4.1 and describe what the fix must deliver. C03 follows RFC 0001 5.3/6.4 -
// two ids are twins only when their canonical decimal spelling is identical
// (1 / "1", -1 / "-1"). "01", "007", "-0", "+1" are distinct identities.
// =============================================================================

describe('Identity integrity', () => {
  describe('C01 structural field collision', () => {
    it('rejects a node property named id', () => {
      const g = new ISONGraph();
      expect(() => g.addNode('T', 'a', { id: 'b' })).toThrow(GraphError);
    });

    it('a rejected add leaves the graph untouched', () => {
      const g = new ISONGraph();
      g.addNode('T', 'keep');
      expect(() => g.addNode('T', 'a', { id: 'b' })).toThrow(GraphError);
      expect(g.hasNode('T', 'a')).toBe(false);
      expect(g.nodeCount()).toBe(1);
    });

    it('updateNode cannot introduce an id property', () => {
      const g = new ISONGraph();
      const node = g.addNode('T', 'a', { name: 'x' });
      expect(() => g.updateNode('T', 'a', { id: 'b' })).toThrow(GraphError);
      expect({ ...node.properties }).toEqual({ name: 'x' });
    });

    it('rejects edge properties named source or target', () => {
      const g = new ISONGraph();
      g.addNode('T', 'a');
      g.addNode('T', 'b');
      expect(() => g.addEdge('R', ['T', 'a'], ['T', 'b'], { source: ':T:b' })).toThrow(GraphError);
      expect(() => g.addEdge('R', ['T', 'a'], ['T', 'b'], { target: ':T:a' })).toThrow(GraphError);
      expect(g.edgeCount()).toBe(0);
    });

    it('catches a mutated property object before serialization', () => {
      const g = new ISONGraph();
      const node = g.addNode('T', 'a');
      (node.properties as any).id = 'b';
      expect(() => g.toIson()).toThrow(GraphError);
      expect(() => g.toIsonl()).toThrow(GraphError);
    });

    it('catches a mutated edge property object before serialization', () => {
      const g = new ISONGraph();
      g.addNode('T', 'a');
      g.addNode('T', 'b');
      const edge = g.addEdge('R', ['T', 'a'], ['T', 'b']);
      (edge.properties as any).source = ':T:b';
      expect(() => g.toIson()).toThrow(GraphError);
    });

    it('keeps names that only resemble structural ones legal', () => {
      const g = new ISONGraph();
      g.addNode('T', 'a', { source: 's', target: 't' });
      g.addNode('T', 'b');
      g.addEdge('R', ['T', 'a'], ['T', 'b'], { id: 'e1' });
      const h = ISONGraph.fromIson(g.toIson());
      expect({ ...h.getNode('T', 'a').properties }).toEqual({ source: 's', target: 't' });
      expect(h.toIson()).toBe(g.toIson());
    });

    it('refuses a duplicate node column in a document', () => {
      expect(() => ISONGraph.fromIson('nodes.T\nid id\nb b')).toThrow(GraphError);
    });

    it('refuses a duplicate edge column in a document', () => {
      const doc = 'nodes.T\nid\n1\n2\nedges.R\nsource target source\n:T:1 :T:2 :T:2';
      expect(() => ISONGraph.fromIson(doc)).toThrow(GraphError);
    });

    it('refuses a duplicate column in ISONL', () => {
      expect(() => ISONGraph.fromIsonl('nodes.T|id id|b b')).toThrow(GraphError);
    });
  });

  describe('C03 order-independent admission', () => {
    const NOT_TWINS: Array<[number | string, number | string]> = [
      ['01', 1], ['007', 7], ['-0', 0], ['+1', 1], ['00', 0],
    ];
    const TWINS: Array<[number | string, number | string]> = [
      [1, '1'], [-1, '-1'], [0, '0'], [10, '10'],
    ];
    const build = (order: Array<number | string>, edge = true) => {
      const g = new ISONGraph();
      for (const id of order) g.addNode('T', id);
      if (edge && order.length === 2) g.addEdge('R', ['T', order[0]], ['T', order[1]]);
      return g;
    };

    it.each(NOT_TWINS)('admits %j and %j in either order', (a, b) => {
      for (const order of [[a, b], [b, a]]) {
        const g = build(order);
        expect(g.hasNode('T', a)).toBe(true);
        expect(g.hasNode('T', b)).toBe(true);
        expect(g.nodeCount()).toBe(2);
      }
    });

    it.each(NOT_TWINS)('round-trips %j and %j as two nodes', (a, b) => {
      const g = build([a, b]);
      const h = ISONGraph.fromIson(g.toIson());
      expect(h.nodeCount()).toBe(2);
      expect(h.hasEdge('R', ['T', a], ['T', b])).toBe(true);
      expect(h.toIson()).toBe(g.toIson());
    });

    it.each(NOT_TWINS)('bytes for %j and %j do not depend on order', (a, b) => {
      expect(build([a, b], false).toIson()).toBe(build([b, a], false).toIson());
    });

    it.each(TWINS)('still refuses the real twins %j and %j in either order', (a, b) => {
      for (const [first, second] of [[a, b], [b, a]]) {
        const g = new ISONGraph();
        g.addNode('T', first);
        expect(() => g.addNode('T', second)).toThrow(DuplicateNodeError);
        expect(g.nodeCount()).toBe(1);
      }
    });

    it('every permutation yields the same bytes', () => {
      const ids: Array<number | string> = ['01', 1, '-0', 0, '007', 7];
      const permute = <T,>(xs: T[]): T[][] =>
        xs.length <= 1 ? [xs] : xs.flatMap((x, i) =>
          permute([...xs.slice(0, i), ...xs.slice(i + 1)]).map((r) => [x, ...r]));
      const outputs = new Set(permute(ids).map((order) => build(order, false).toIson()));
      expect(outputs.size).toBe(1);
    });

    it('a padded reference does not reach the integer node', () => {
      const doc = 'nodes.T\nid\n1\n2\nedges.R\nsource target\n:T:01 :T:2';
      expect(() => ISONGraph.fromIson(doc)).toThrow(GraphError);
    });

    it('a negative-zero reference is a string reference', () => {
      const doc = 'nodes.T\nid\n0\n1\nedges.R\nsource target\n:T:-0 :T:1';
      expect(() => ISONGraph.fromIson(doc)).toThrow(GraphError);
    });

    it('a padded reference reaches the padded node when present', () => {
      const doc = 'nodes.T\nid\n"01"\n1\nedges.R\nsource target\n:T:01 :T:1';
      const g = ISONGraph.fromIson(doc);
      expect(g.hasEdge('R', ['T', '01'], ['T', 1])).toBe(true);
    });

    it('removing one non-twin keeps the other, and reinsertion works', () => {
      const g = build(['01', 1], false);
      g.removeNode('T', '01');
      expect(g.hasNode('T', 1)).toBe(true);
      g.addNode('T', '01');
      expect(g.nodeCount()).toBe(2);
    });
  });
});

describe('Structural field contexts (C01)', () => {
  it('names the property and the reason in the error', () => {
    const g = new ISONGraph();
    expect(() => g.addNode('T', 'a', { id: 'b' })).toThrow(InvalidPropertyNameError);
    expect(() => g.addNode('T', 'a', { id: 'b' })).toThrow(/structural column/);
  });

  it('lets a simple-graph edge carry a key property', () => {
    const g = new ISONGraph();
    g.addNode('T', 'a');
    g.addNode('T', 'b');
    g.addEdge('R', ['T', 'a'], ['T', 'b'], { key: 'k1' });
    expect(ISONGraph.fromIson(g.toIson()).toIson()).toBe(g.toIson());
  });

  it('raises a specific DuplicateColumnError', () => {
    let caught: unknown;
    try {
      ISONGraph.fromIson('nodes.T\nid id\nb b');
    } catch (e) {
      caught = e;
    }
    expect(caught).toBeInstanceOf(DuplicateColumnError);
    expect((caught as DuplicateColumnError).column).toBe('id');
    expect((caught as DuplicateColumnError).block).toBe('nodes.T');
  });

  it('only checks the blocks the graph reads', () => {
    const doc = 'nodes.T\nid\n1\n\ntable.other\na a\n1 2';
    expect(ISONGraph.fromIson(doc).nodeCount()).toBe(1);
  });
});
