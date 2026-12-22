//! Core Conformance Corpus runner for the Rust port.
//! Reads vectors/manifest.ison with ison-rs and checks the `rust` column.
//! Grammar and columns: vectors/README.md.
//!
//! `reject:<Name>` is matched against the `GraphError` variant name.

use ison_graph::{GraphError, ISONGraph};
use ison_rs::Value;
use std::path::PathBuf;

fn vectors_dir() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR"))
        .join("..")
        .join("vectors")
}

fn read(rel: &str) -> String {
    let p = vectors_dir().join(rel);
    std::fs::read_to_string(&p).unwrap_or_else(|e| panic!("cannot read {}: {e}", p.display()))
}

struct Row {
    id: String,
    file: String,
    semantic: String,
    directed: bool,
    nodes: usize,
    edges: usize,
    canonical: Option<String>,
    expect: String,
}

fn text(v: Option<&Value>) -> Option<String> {
    match v {
        Some(Value::String(s)) => Some(s.clone()),
        _ => None,
    }
}

fn rows() -> Vec<Row> {
    let doc = ison_rs::parse(&read("manifest.ison")).expect("manifest parses");
    let block = doc
        .blocks
        .iter()
        .find(|b| b.kind == "table" && b.name == "vectors")
        .expect("table.vectors");
    block
        .rows
        .iter()
        .map(|r| Row {
            id: text(r.get("id")).expect("id"),
            file: text(r.get("file")).expect("file"),
            semantic: text(r.get("semantic")).expect("semantic"),
            directed: matches!(r.get("directed"), Some(Value::Bool(true))),
            nodes: r.get("nodes").and_then(Value::as_int).expect("nodes") as usize,
            edges: r.get("edges").and_then(Value::as_int).expect("edges") as usize,
            canonical: text(r.get("canonical")),
            expect: text(r.get("rust")).expect("rust"),
        })
        .collect()
}

fn load(rel: &str, text: &str) -> Result<ISONGraph, GraphError> {
    if rel.ends_with(".isonl") {
        ISONGraph::from_isonl(text, None)
    } else {
        ISONGraph::from_ison(text, None)
    }
}

fn emit(g: &ISONGraph) -> String {
    format!("{}\n", g.to_ison())
}

fn variant(e: &GraphError) -> String {
    let d = format!("{e:?}");
    d.split(['(', ' ', '{']).next().unwrap_or("").to_string()
}

#[test]
fn manifest_has_rows() {
    assert!(!rows().is_empty());
}

#[test]
fn is_admitted_no_todo_in_its_column() {
    let todo: Vec<String> = rows()
        .into_iter()
        .filter(|r| r.expect == "todo")
        .map(|r| r.id)
        .collect();
    assert!(todo.is_empty(), "todo cells: {todo:?}");
}

#[test]
fn every_vector_behaves_as_the_manifest_says() {
    let mut failures = Vec::new();
    for row in rows() {
        if let Err(msg) = check(&row) {
            failures.push(format!("{}: {msg}", row.id));
        }
    }
    assert!(failures.is_empty(), "\n{}", failures.join("\n"));
}

fn check(row: &Row) -> Result<(), String> {
    let text = read(&row.file);

    if let Some(name) = row.expect.strip_prefix("reject:") {
        return match load(&row.file, &text) {
            Ok(_) => Err(format!("expected reject:{name}, but it loaded")),
            Err(e) if variant(&e) == name => Ok(()),
            Err(e) => Err(format!("expected reject:{name}, got {} ({e})", variant(&e))),
        };
    }

    let g = load(&row.file, &text).map_err(|e| format!("did not load: {} ({e})", variant(&e)))?;
    if g.directed != row.directed {
        return Err(format!("directed {} != {}", g.directed, row.directed));
    }
    // An out_of_domain vector with 0 nodes and 0 edges is one the spec says
    // must be refused: its counts are "nothing", not a load result, so a
    // `defect` cell (the port loaded it anyway) cannot pin them. The observed
    // counts are recorded in the README Findings row instead.
    let refused_by_spec = row.semantic == "out_of_domain" && row.nodes == 0 && row.edges == 0;
    if !(row.expect == "defect" && refused_by_spec) {
        if g.node_count() != row.nodes {
            return Err(format!("nodes {} != {}", g.node_count(), row.nodes));
        }
        if g.edge_count() != row.edges {
            return Err(format!("edges {} != {}", g.edge_count(), row.edges));
        }
    }

    let out = emit(&g);
    let again = |s: &str| -> Result<String, String> {
        load("x.ison", s)
            .map(|g| emit(&g))
            .map_err(|e| format!("output does not reload: {e}"))
    };
    match row.expect.as_str() {
        "defect" => {
            if again(&out)? != out {
                return Err("output is not idempotent".into());
            }
        }
        "pass" => {
            if out != text {
                return Err(format!(
                    "output differs from the file:\n--- file\n{text}--- out\n{out}"
                ));
            }
        }
        "pass:canonicalized" => {
            let want = read(row.canonical.as_deref().ok_or("no canonical file")?);
            if out != want {
                return Err(format!(
                    "output differs from canonical:\n--- want\n{want}--- out\n{out}"
                ));
            }
            if again(&out)? != out {
                return Err("output is not idempotent".into());
            }
        }
        "pass:lossy" => {
            if out == text {
                return Err(
                    "pass:lossy but output equals the file - promote the cell to pass".into(),
                );
            }
            if again(&out)? != out {
                return Err("output is not idempotent".into());
            }
        }
        other => return Err(format!("unknown expectation {other:?}")),
    }
    Ok(())
}

/// Observation mode: prints what the port actually does, one line per vector.
/// `cargo test --offline --test vectors observe -- --ignored --nocapture`
#[test]
#[ignore]
fn observe() {
    for row in rows() {
        let text = read(&row.file);
        let line = match load(&row.file, &text) {
            Err(e) => format!("ERR {} | {e}", variant(&e)),
            Ok(g) => {
                let out = emit(&g);
                let canon = row.canonical.as_deref().map(|c| out == read(c));
                let idem = load("x.ison", &out).map(|h| emit(&h) == out);
                format!(
                    "OK directed={} nodes={} edges={} eq_file={} eq_canon={:?} idem={:?}",
                    g.directed,
                    g.node_count(),
                    g.edge_count(),
                    out == text,
                    canon,
                    idem.ok()
                )
            }
        };
        println!(
            "{:<48} want[d={} n={} e={}] {}",
            row.id, row.directed, row.nodes, row.edges, line
        );
        if let Ok(g) = load(&row.file, &text) {
            let out = emit(&g);
            if out != text {
                let want = row.canonical.as_deref().map(read).unwrap_or(text.clone());
                println!("    file: {}", text.replace(char::from(10u8), "|"));
                println!("    out : {}", out.replace(char::from(10u8), "|"));
                if want != text {
                    println!("    want: {}", want.replace(char::from(10u8), "|"));
                }
            }
        }
    }
}
