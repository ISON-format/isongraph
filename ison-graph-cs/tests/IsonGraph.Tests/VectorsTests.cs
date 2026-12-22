// Core Conformance Corpus runner for the C# port.
// Reads vectors/manifest.ison with Ison.Parser and checks the "cs" column.
// Grammar and columns: vectors/README.md. reject:<Name> is matched against the
// exception's class name.

using IsonGraph;
using IsonParser;
using Xunit;

namespace IsonGraph.Tests;

public class VectorsTests
{
    private const string Port = "cs";

    private sealed record VectorRow(
        string Id, string File, string Semantic, bool Directed, long Nodes, long Edges,
        string? Canonical, string Expect);

    private static readonly string VectorsDir = FindVectors();

    private static string FindVectors()
    {
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        while (dir != null)
        {
            var candidate = System.IO.Path.Combine(dir.FullName, "vectors", "manifest.ison");
            if (System.IO.File.Exists(candidate)) return System.IO.Path.Combine(dir.FullName, "vectors");
            dir = dir.Parent;
        }
        throw new InvalidOperationException("vectors/manifest.ison not found above " + AppContext.BaseDirectory);
    }

    private static string Read(string rel) => System.IO.File.ReadAllText(System.IO.Path.Combine(VectorsDir, rel));

    private static string? Str(Dictionary<string, object?> r, string key) => r.TryGetValue(key, out var v) ? v as string : null;

    private static readonly List<VectorRow> Rows = LoadRows();

    private static List<VectorRow> LoadRows()
    {
        var doc = IsonParser.Ison.Loads(Read("manifest.ison"));
        var block = doc.Blocks.Single(b => b.Kind == "table" && b.Name == "vectors");
        return block.Rows.Select(r => new VectorRow(
            Str(r, "id")!, Str(r, "file")!, Str(r, "semantic")!,
            r["directed"] is true, Convert.ToInt64(r["nodes"]), Convert.ToInt64(r["edges"]),
            Str(r, "canonical"), Str(r, Port)!)).ToList();
    }

    public static IEnumerable<object[]> Ids() => Rows.Select(r => new object[] { r.Id });

    private static ISONGraph Load(string rel, string text)
        => rel.EndsWith(".isonl", StringComparison.Ordinal) ? ISONGraph.FromIsonl(text) : ISONGraph.FromIson(text);

    private static string Emit(ISONGraph g) => g.ToIson() + (char)10;

    [Fact]
    public void ManifestHasRows() => Assert.NotEmpty(Rows);

    [Fact]
    public void IsAdmittedNoTodoInItsColumn()
        => Assert.Empty(Rows.Where(r => r.Expect == "todo").Select(r => r.Id));

    [Theory]
    [MemberData(nameof(Ids))]
    public void BehavesAsTheManifestSays(string id)
    {
        var row = Rows.Single(r => r.Id == id);
        var text = Read(row.File);

        if (row.Expect.StartsWith("reject:", StringComparison.Ordinal))
        {
            var want = row.Expect.Substring("reject:".Length);
            string got = "";
            try { Load(row.File, text); }
            catch (Exception e) { got = e.GetType().Name; }
            Assert.Equal(want, got);
            return;
        }

        var g = Load(row.File, text);
        Assert.Equal(row.Directed, g.Directed);
        // An out_of_domain vector with 0 nodes and 0 edges is one the spec says
        // must be refused; a `defect` cell (the port loaded it) cannot pin its
        // counts. The Findings row in vectors/README.md records what loaded.
        var refusedBySpec = row.Semantic == "out_of_domain" && row.Nodes == 0 && row.Edges == 0;
        if (!(row.Expect == "defect" && refusedBySpec))
        {
            Assert.Equal(row.Nodes, (long)g.NodeCount());
            Assert.Equal(row.Edges, (long)g.EdgeCount());
        }

        var output = Emit(g);
        switch (row.Expect)
        {
            case "defect":
                Assert.Equal(output, Emit(ISONGraph.FromIson(output)));
                break;
            case "pass":
                Assert.Equal(text, output);
                break;
            case "pass:canonicalized":
                Assert.Equal(Read(row.Canonical!), output);
                Assert.Equal(output, Emit(ISONGraph.FromIson(output)));
                break;
            case "pass:lossy":
                // The loss must be real: if the port now preserves the input,
                // the cell is stale and should become "pass".
                Assert.NotEqual(text, output);
                Assert.Equal(output, Emit(ISONGraph.FromIson(output)));
                break;
            default:
                throw new InvalidOperationException($"unknown expectation '{row.Expect}' for {Port}");
        }
    }

    // Observation mode: ISON_CORPUS_OBSERVE=<file> writes what the port does,
    // one block per vector, so cells are set from observed behaviour.
    [Fact]
    public void Observe()
    {
        var target = Environment.GetEnvironmentVariable("ISON_CORPUS_OBSERVE");
        if (string.IsNullOrEmpty(target)) return;
        var nl = ((char)10).ToString();
        var lines = new List<string>();
        foreach (var row in Rows)
        {
            var text = Read(row.File);
            string line;
            try
            {
                var g = Load(row.File, text);
                var output = Emit(g);
                var canon = row.Canonical == null ? "n/a" : (output == Read(row.Canonical)).ToString();
                var idem = Emit(ISONGraph.FromIson(output)) == output;
                line = $"OK directed={g.Directed} nodes={g.NodeCount()} edges={g.EdgeCount()} eq_file={output == text} eq_canon={canon} idem={idem}";
                if (output != text)
                {
                    line += nl + "    file: " + text.Replace(nl, "|") + nl + "    out : " + output.Replace(nl, "|");
                    if (row.Canonical != null) line += nl + "    want: " + Read(row.Canonical).Replace(nl, "|");
                }
            }
            catch (Exception e)
            {
                line = $"ERR {e.GetType().Name} | {e.Message}";
            }
            lines.Add($"{row.Id,-48} want[d={row.Directed} n={row.Nodes} e={row.Edges}] {line}");
        }
        System.IO.File.WriteAllText(target, string.Join(nl, lines) + nl);
    }
}
