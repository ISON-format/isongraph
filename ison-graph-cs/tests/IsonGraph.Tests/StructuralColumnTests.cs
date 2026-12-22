// A property named like a structural column used to overwrite the node's id
// (or an edge's source/target) in the written file: the document row is keyed
// by column name, while the header still listed both columns. Node "a" with
// property id = "b" was written "id id" / "b b" and came back as node "b".

using Xunit;

namespace IsonGraph.Tests;

public class StructuralColumnTests
{
    private static ISONGraph TwoNodes()
    {
        var g = new ISONGraph();
        g.AddNode("T", "a");
        g.AddNode("T", "b");
        return g;
    }

    [Fact]
    public void NodePropertyNamedIdIsRefused()
    {
        var g = new ISONGraph();
        var ex = Assert.Throws<ArgumentException>(
            () => g.AddNode("T", "a", Props.Of(("id", "b"))));
        Assert.Contains("'id'", ex.Message);
        // Nothing was added, so there is nothing to corrupt.
        Assert.Equal(0, g.NodeCount());
    }

    [Fact]
    public void UpdateNodeWithIdIsRefusedAndChangesNothing()
    {
        var g = new ISONGraph();
        g.AddNode("T", "a", Props.Of(("name", "x")));
        Assert.Throws<ArgumentException>(
            () => g.UpdateNode("T", "a", Props.Of(("name", "y"), ("id", "z"))));
        // The valid half of the call must not have been applied.
        var node = g.GetNode("T", "a");
        Assert.Equal("x", PropertyValue.ValueText(node.Properties["name"]));
        Assert.False(node.Properties.ContainsKey("id"));
    }

    [Theory]
    [InlineData("source")]
    [InlineData("target")]
    public void EdgePropertiesNamedSourceOrTargetAreRefused(string name)
    {
        var g = TwoNodes();
        var ex = Assert.Throws<ArgumentException>(() =>
            g.AddEdge("KNOWS", new NodeRef("T", "a"), new NodeRef("T", "b"),
                      Props.Of((name, "c"))));
        Assert.Contains($"'{name}'", ex.Message);
        Assert.Equal(0, g.EdgeCount());
    }

    [Fact]
    public void StructuralNamesAreOnlyReservedWhereTheyAreColumns()
    {
        // source/target are ordinary node properties and id is an ordinary
        // edge property: they are not columns of that block kind.
        var g = new ISONGraph();
        g.AddNode("T", "a", Props.Of(("source", "s"), ("target", "t")));
        g.AddNode("T", "b");
        g.AddEdge("KNOWS", new NodeRef("T", "a"), new NodeRef("T", "b"),
                  Props.Of(("id", "e1"), ("key", "k")));
        var text = g.ToIson();
        var back = ISONGraph.FromIson(text);
        Assert.Equal(text, back.ToIson());
        Assert.Equal("s", PropertyValue.ValueText(back.GetNode("T", "a").Properties["source"]));
        Assert.Equal("e1", PropertyValue.ValueText(back.Edges("KNOWS").Single().Properties["id"]));
    }

    [Fact]
    public void PropertiesChangedBehindTheGraphsBackAreCaughtWhenWriting()
    {
        // Node.Properties is a public dictionary, so the check at AddNode is
        // not enough: writing must refuse rather than emit a corrupt file.
        var g = new ISONGraph();
        g.AddNode("T", "a").Properties["id"] = "b";
        Assert.Throws<ArgumentException>(() => g.ToIson());
        Assert.Throws<ArgumentException>(() => g.ToIsonl());
    }

    [Fact]
    public void DuplicateColumnInAFileIsRefused()
    {
        // What the old writer produced for the case above. The library cannot
        // repair it - the original id is not in the file - so it must say so
        // instead of loading node "b".
        var ex = Assert.Throws<DuplicateColumnError>(
            () => ISONGraph.FromIson("nodes.T\nid id\na b\n"));
        Assert.Equal("T", ex.Block);
        Assert.Equal("id", ex.Column);

        var edges = Assert.Throws<DuplicateColumnError>(() => ISONGraph.FromIson(
            "nodes.T\nid\na\nb\n\nedges.KNOWS\nsource source target\n:T:a :T:a :T:b\n"));
        Assert.Equal("KNOWS", edges.Block);
        Assert.Equal("source", edges.Column);

        // Any duplicated column is ambiguous, not just the structural ones.
        var other = Assert.Throws<DuplicateColumnError>(
            () => ISONGraph.FromIson("nodes.T\nid name name\na x y\n"));
        Assert.Equal("name", other.Column);
    }

    [Fact]
    public void DuplicateColumnInIsonlIsRefused()
    {
        var ex = Assert.Throws<DuplicateColumnError>(
            () => ISONGraph.FromIsonl("nodes.T|id id|a b\n"));
        Assert.Equal("T", ex.Block);
        Assert.Equal("id", ex.Column);
    }

    [Fact]
    public void AValidGraphIsUnaffectedByTheColumnChecks()
    {
        var g = TwoNodes();
        g.AddEdge("KNOWS", new NodeRef("T", "a"), new NodeRef("T", "b"), Props.Of(("w", 1L)));
        var a = ISONGraph.FromIson(g.ToIson());
        var b = ISONGraph.FromIsonl(g.ToIsonl());
        Assert.Equal(2, a.NodeCount());
        Assert.Equal(1, a.EdgeCount());
        Assert.Equal(g.ToIson(), b.ToIson());
    }
}
