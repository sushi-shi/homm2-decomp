"""`homm2 ripple`: status per edge kind, merges with and without conflicts, and
the export's checks, refusals and push.

Everything runs on temporary repositories with a local bare repository as
`origin`; no network and no compiler. The generated tree is one file, put on
the source branch by the real publisher, and every edge check is a stub.
"""
from __future__ import annotations

import contextlib
import io
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
import unittest.mock

from homm2.workflow import ripple
from homm2.clean import clean_source

DECOMP, SOURCE, ENGINE = "decomp-gold-2.1-buka", "source-gold-2.1-buka", "engine-gold-2.1-buka"
CLASSIC = "classic-gold-2.1-buka"

CONFIG = f"""
remote = "origin"

[branch.decomp]
ref = "{DECOMP}"
[branch.source]
ref = "{SOURCE}"
[branch.engine]
ref = "{ENGINE}"
about = "Hand-edited, compatible engine"
[branch.new-world]
ref = "new-world"
[branch.classic]
ref = "classic-gold-2.1-buka"
[branch.pol]
ref = "decomp-pol-2.0"
[branch.ironfist]
planned = true

[[edge]]
from = "decomp"
to = "source"
kind = "export"
[[edge.check]]
name = "byte-exact"
where = "upstream"
run = ["true"]
[[edge.check]]
name = "build"
run = ["true"]

[[edge]]
from = "source"
to = "classic"
kind = "export"
clean = ["--classic-from", "{{upstream}}"]
[[edge.check]]
name = "classic build"
run = ["true"]

[[edge]]
from = "source"
to = "engine"
kind = "merge"
own = ["README.md"]
[[edge.check]]
name = "engine build"
run = ["true"]

[[edge]]
from = "engine"
to = "new-world"
kind = "merge"
[[edge.check]]
name = "tests"
run = ["true"]

[[edge]]
from = "decomp"
to = "pol"
kind = "none"

[[edge]]
from = "engine"
to = "ironfist"
kind = "merge"
"""


def git(cwd, *argv, input=None):
    return subprocess.run(("git", *argv), cwd=cwd, check=True, text=True, input=input,
                          capture_output=True).stdout.strip()


class Lines(list):
    """A Log sink; keeps the messages without the `[ripple] ` prefix."""

    def __call__(self, line):
        self.append(line.removeprefix("[ripple] "))

    def text(self):
        return "\n".join(self)


def passed(check, tree, log):
    return ripple.CheckResult(check, "passed")


def failed(check, tree, log):
    return ripple.CheckResult(check, "failed", "exited 1")


class Repo(unittest.TestCase):
    """A work repository on decomp with a bare `origin`."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        base = Path(self.tmp.name).resolve()
        self.origin = base / "origin.git"
        git(base, "init", "-q", "--bare", str(self.origin))
        self.root = base / "work"
        self.root.mkdir()
        git(self.root, "init", "-q", "-b", DECOMP)
        git(self.root, "config", "user.name", "Test")
        git(self.root, "config", "user.email", "test@example.invalid")
        git(self.root, "remote", "add", "origin", str(self.origin))
        self.graph = ripple.load(CONFIG)
        self.git = ripple.Git(self.root)
        self.base = self.commit("start", {".gitignore": "build/\n", "src/a.cpp": "a1\n"})

    def log(self):
        log = ripple.Log(Lines())
        self.addCleanup(log.close)
        return log

    def commit(self, message, files):
        for name, text in files.items():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        git(self.root, "add", "-A")
        git(self.root, "commit", "-q", "-m", message)
        return git(self.root, "rev-parse", "HEAD")

    def push(self, *refs):
        git(self.root, "push", "-q", "origin", *refs)

    def generate(self, tools, out, branch, arguments=(), log=None):
        """`homm2 clean --publish` of a tree that holds only src/a.cpp."""
        options = dict(zip(arguments[::2], arguments[1::2]))
        made_from = Path(options.get("--classic-from", tools))
        (out / "src").mkdir(parents=True)
        (out / clean_source.GENERATED_MARKER).write_text(clean_source.GENERATED_MARKER_CONTENT)
        (out / "src/a.cpp").write_text(git(made_from, "show", "HEAD:src/a.cpp") + "\n")
        with contextlib.redirect_stdout(io.StringIO()):
            clean_source.publish(out, branch, source_root=made_from,
                                 publish_parent=options.get("--publish-parent"))

    def generated(self):
        """The source branch's new tip, exported from the current decomp commit."""
        with tempfile.TemporaryDirectory() as scratch:
            self.generate(self.root, Path(scratch).resolve() / "tree", SOURCE)
        return self.git.commit(f"refs/heads/{SOURCE}")

    def export(self, name, push=False, runner=passed):
        return ripple.export(self.root, self.graph, name, push=push, fetch_first=False,
                             log=self.log(), generate=self.generate, runner=runner)

    def edges(self):
        tips, edges = ripple.collect(self.git, self.graph)
        return {e.edge.down.key: e for e in edges}, tips


class StatusTests(Repo):
    def test_export_level_and_behind(self):
        self.generated()
        edges, _ = self.edges()
        self.assertEqual(edges["source"].state, "level")
        self.commit("more", {"src/a.cpp": "a2\n"})
        self.commit("more again", {"src/a.cpp": "a3\n"})
        edges, _ = self.edges()
        self.assertEqual(edges["source"].state, "behind")
        self.assertEqual(edges["source"].data["behind"], 2)
        self.assertIn("has 2 commit(s) since", edges["source"].summary)

    def test_merge_level_behind_and_unrelated(self):
        git(self.root, "branch", ENGINE, self.generated())
        edges, _ = self.edges()
        self.assertEqual(edges["engine"].state, "level")
        self.commit("more", {"src/a.cpp": "a2\n"})
        self.generated()
        edges, _ = self.edges()
        # The export and the decomp commit it carries as its second parent.
        self.assertEqual((edges["engine"].state, edges["engine"].data["missing"]), ("behind", 2))
        orphan = git(self.root, "commit-tree", f"{self.base}^{{tree}}", "-m", "unrelated")
        git(self.root, "update-ref", f"refs/heads/{ENGINE}", orphan)
        edges, _ = self.edges()
        self.assertTrue(edges["engine"].data["unrelated"])
        self.assertIn("shares no history", edges["engine"].summary)

    def test_planned_and_none_edges_do_not_count(self):
        git(self.root, "branch", "decomp-pol-2.0")
        self.commit("more", {"src/a.cpp": "a2\n"})
        edges, _ = self.edges()
        self.assertEqual(edges["ironfist"].state, "planned")
        self.assertEqual(edges["pol"].state, "reported")
        self.assertEqual(edges["pol"].data["upstream_since"], 1)

    def test_local_ahead_and_behind_origin(self):
        git(self.root, "branch", ENGINE, self.generated())
        git(self.root, "branch", "new-world", ENGINE)
        git(self.root, "branch", "decomp-pol-2.0")
        self.export("classic")
        self.push(DECOMP, SOURCE, CLASSIC, ENGINE, "new-world", "decomp-pol-2.0")
        out = Lines()
        self.assertEqual(ripple.status(self.git, self.graph, fetch_first=True, as_json=False,
                                       out=out), 0, out.text())
        self.assertIn("engine -> new-world merge", out.text())
        self.commit("lane work", {"src/a.cpp": "a2\n"})       # decomp ahead
        _, tips = self.edges()
        decomp = next(t for t in tips if t.branch.key == "decomp")
        self.assertEqual(decomp.relation(), "local 1 ahead of origin (not pushed)")
        self.assertTrue(decomp.unpushed)
        self.push(DECOMP)
        git(self.root, "reset", "-q", "--hard", self.base)    # decomp behind
        _, tips = self.edges()
        decomp = next(t for t in tips if t.branch.key == "decomp")
        self.assertEqual(decomp.relation(), "local 1 behind origin")
        self.assertFalse(decomp.unpushed)
        self.assertEqual(decomp.commit, git(self.root, "rev-parse", f"origin/{DECOMP}"))

    def test_json(self):
        git(self.root, "branch", ENGINE, self.generated())
        out = Lines()
        self.assertEqual(ripple.status(self.git, self.graph, fetch_first=False, as_json=True,
                                       out=out), 1)           # nothing is pushed
        data = json.loads(out.text())
        engine = next(b for b in data["branches"] if b["key"] == "engine")
        self.assertEqual(engine["about"], "Hand-edited, compatible engine")
        self.assertFalse(data["level"])
        states = {e["to"]: e["state"] for e in data["edges"]}
        self.assertEqual(states["engine"], "level")
        self.assertEqual(states["new-world"], "behind")


class MergeTests(Repo):
    def setUp(self):
        super().setUp()
        git(self.root, "checkout", "-q", "-b", ENGINE, self.generated())
        self.engine = self.commit("Type-safe engine interface", {"engine.h": "enum class Id {};\n"})
        git(self.root, "checkout", "-q", "-b", "new-world")
        self.commit("New World adds a platform", {"src/PLATFORM/sdl.cpp": "sdl\n"})
        git(self.root, "checkout", "-q", DECOMP)
        self.push(DECOMP, SOURCE, ENGINE, "new-world")

    def next_source(self):
        decomp = self.commit("more", {"src/a.cpp": "a2\n"})
        return decomp, self.generated()

    def test_export_reaches_new_world_through_hand_edited_engine(self):
        decomp, second = self.next_source()
        self.push(DECOMP, SOURCE)
        seen = []

        def check(check, tree, log):
            seen.append(check.name)
            self.assertEqual((tree / "src/a.cpp").read_text(), "a2\n")
            self.assertEqual((tree / "engine.h").read_text(), "enum class Id {};\n")
            return ripple.CheckResult(check, "passed")

        log = self.log()
        rc = ripple.merge(self.root, self.graph, "engine", push=True, fetch_first=False,
                          log=log, runner=check)
        self.assertEqual(rc, 0, log.out.text())
        engine = git(self.origin, "rev-parse", ENGINE)
        self.assertTrue(self.git.is_ancestor(second, engine))
        self.assertTrue(self.git.is_ancestor(self.engine, engine))
        self.assertIn(f"The export of decomp {decomp[:9]}.",
                      git(self.root, "log", "-1", "--format=%B", engine))
        edges, _ = self.edges()
        self.assertEqual(edges["engine"].state, "level")
        self.assertEqual(edges["new-world"].state, "behind")

        log = self.log()
        rc = ripple.merge(self.root, self.graph, "new-world", push=True, fetch_first=False,
                          log=log, runner=check)
        self.assertEqual(rc, 0, log.out.text())
        self.assertTrue(self.git.is_ancestor(engine, git(self.origin, "rev-parse", "new-world")))
        self.assertEqual(git(self.origin, "show", "new-world:src/PLATFORM/sdl.cpp"), "sdl")
        self.assertEqual(seen, ["engine build", "tests"])
        for branch in ("engine", "new-world"):
            self.assertFalse((self.root / f"build/ripple/merge-{branch}").exists())

    def test_new_world_push_waits_for_local_engine_merge(self):
        self.next_source()
        self.push(DECOMP, SOURCE)
        ripple.merge(self.root, self.graph, "engine", push=False, fetch_first=False,
                     log=self.log(), runner=passed)
        with self.assertRaisesRegex(ripple.RippleError, f"push {ENGINE} first"):
            ripple.merge(self.root, self.graph, "new-world", push=True, fetch_first=False,
                         log=self.log(), runner=passed)

    def test_push_waits_for_the_upstream_push(self):
        self.next_source()
        with self.assertRaisesRegex(ripple.RippleError, f"push {SOURCE} first"):
            ripple.merge(self.root, self.graph, "engine", push=True, fetch_first=False,
                         log=self.log(), runner=passed)

    def test_conflict_leaves_the_worktree(self):
        git(self.root, "checkout", "-q", ENGINE)
        self.commit("A manual engine edit", {"src/a.cpp": "engine\n"})
        git(self.root, "checkout", "-q", DECOMP)
        self.next_source()
        log = self.log()
        rc = ripple.merge(self.root, self.graph, "engine", push=False, fetch_first=False, log=log,
                          runner=passed)
        self.assertEqual(rc, 1)
        self.assertIn("conflicts in 1 file(s)", log.out.text())
        self.assertIn("  src/a.cpp", log.out)
        tree = self.root / "build/ripple/merge-engine"
        self.assertTrue((tree / "src/a.cpp").read_text().startswith("<<<<<<<"))
        with self.assertRaisesRegex(ripple.RippleError, "in the middle of a merge"):
            ripple.merge(self.root, self.graph, "engine", push=False, fetch_first=False,
                         log=self.log(), runner=passed)
        (tree / "src/a.cpp").write_text("both\n")
        git(tree, "commit", "-q", "-a", "--no-edit")
        rc = ripple.merge(self.root, self.graph, "engine", push=False, fetch_first=False,
                          log=self.log(), runner=passed)
        self.assertEqual(rc, 0)
        self.assertEqual(git(self.root, "show", f"{ENGINE}:src/a.cpp"), "both")

    def test_the_receiving_branch_keeps_its_own_files(self):
        """Also where Git would merge them without a conflict."""
        lines = "".join(f"{number}\n" for number in range(20))
        for branch in (SOURCE, ENGINE):
            git(self.root, "checkout", "-q", branch)
            if branch == ENGINE:
                git(self.root, "merge", "-q", "--no-edit", SOURCE)
                self.commit("A manual engine README", {"README.md": lines + "engine\n"})
            else:
                self.commit("A README", {"README.md": lines})
        git(self.root, "checkout", "-q", SOURCE)
        self.commit("A longer README and code", {"README.md": "source\n" + lines,
                                                 "src/new.cpp": "new\n"})
        git(self.root, "checkout", "-q", DECOMP)
        log = self.log()
        rc = ripple.merge(self.root, self.graph, "engine", push=False, fetch_first=False,
                          log=log, runner=passed)
        self.assertEqual(rc, 0)
        self.assertEqual(git(self.root, "show", f"{ENGINE}:README.md") + "\n", lines + "engine\n")
        self.assertEqual(git(self.root, "show", f"{ENGINE}:src/new.cpp"), "new")
        self.assertIn(f"{ENGINE} keeps its own README.md", log.out.text())
        self.assertEqual(len(git(self.root, "rev-list", "--parents", "-1", ENGINE).split()), 3)

    def test_failed_check_keeps_the_merge_local(self):
        self.next_source()
        before = git(self.origin, "rev-parse", ENGINE)
        rc = ripple.merge(self.root, self.graph, "engine", push=False, fetch_first=False,
                          log=self.log(), runner=failed)
        self.assertEqual(rc, 1)
        self.assertTrue((self.root / "build/ripple/merge-engine").is_dir())
        self.assertEqual(git(self.origin, "rev-parse", ENGINE), before)

    def test_publisher_refuses_the_engine_branch(self):
        """The engine can point at an export, whose message looks generated."""
        git(self.root, "branch", "-f", ENGINE, SOURCE)
        self.commit("the graph", {"config/branches.toml": CONFIG})
        with self.assertRaisesRegex(SystemExit, "takes merges"), \
                tempfile.TemporaryDirectory() as scratch:
            self.generate(self.root, Path(scratch).resolve() / "tree", ENGINE)


class ExportTests(Repo):
    def setUp(self):
        super().setUp()
        self.checked = []

    def run_export(self, push, runner=None):
        def record(check, tree, log):
            self.checked.append((check.name, tree.name))
            return passed(check, tree, log)

        return self.export("source", push, runner or record)

    def test_refuses_a_dirty_checkout_and_another_branch(self):
        (self.root / "notes.txt").write_text("x\n")
        with self.assertRaisesRegex(ripple.RippleError, "dirty checkout"):
            self.run_export(push=False)
        (self.root / "notes.txt").unlink()
        git(self.root, "checkout", "-q", "-b", "lane/x")
        with self.assertRaisesRegex(ripple.RippleError, "on lane/x"):
            self.run_export(push=False)
        self.assertEqual(self.checked, [])

    def test_exports_checks_and_pushes_a_fast_forward(self):
        self.push(DECOMP)
        self.assertEqual(self.run_export(push=True), 0)
        self.assertEqual(self.checked, [("byte-exact", "work"), ("build", "clone")])
        source = self.git.commit(f"refs/heads/{SOURCE}")
        self.assertEqual(git(self.origin, "rev-parse", SOURCE), source)
        self.assertEqual(ripple.recorded_source(self.git, source), self.base)
        self.commit("more", {"src/a.cpp": "a2\n"})
        self.push(DECOMP)
        self.assertEqual(self.run_export(push=True), 0)
        self.assertEqual(git(self.origin, "rev-parse", f"{SOURCE}^"), source)
        self.assertFalse(any((self.root / "build/ripple").glob("export-*/")))

    def test_an_export_continues_the_published_source(self):
        """Also when the local source branch is missing or behind."""
        self.push(DECOMP)
        self.assertEqual(self.run_export(push=True), 0)
        published = self.git.commit(f"refs/heads/{SOURCE}")
        git(self.root, "branch", "-D", SOURCE)
        self.commit("more", {"src/a.cpp": "a2\n"})
        self.assertEqual(self.run_export(push=False), 0)
        self.assertEqual(self.git.commit(f"refs/heads/{SOURCE}^"), published)

    def test_refuses_a_source_branch_that_diverged(self):
        self.push(DECOMP)
        self.generated()
        other = git(self.root, "commit-tree", f"{self.base}^{{tree}}", "-m", "someone else's")
        git(self.root, "push", "-q", "origin", f"{other}:refs/heads/{SOURCE}")
        with self.assertRaisesRegex(ripple.RippleError, "not be a fast-forward"):
            self.run_export(push=True)
        self.assertEqual(self.checked, [])

    def test_refuses_a_source_branch_checked_out_elsewhere(self):
        self.generated()
        git(self.root, "worktree", "add", "-q", str(Path(self.tmp.name) / "reading"), SOURCE)
        with self.assertRaisesRegex(ripple.RippleError, "checked out at"):
            self.run_export(push=False)

    def test_refuses_to_push_an_export_of_an_unpushed_decomp_commit(self):
        self.push(DECOMP)
        self.commit("lane work", {"src/a.cpp": "a2\n"})
        with self.assertRaisesRegex(ripple.RippleError, f"push {DECOMP} first"):
            self.run_export(push=True)

    def test_an_inexact_decomp_generates_nothing(self):
        source = self.generated()
        self.commit("more", {"src/a.cpp": "a2\n"})
        self.assertEqual(self.run_export(push=False, runner=failed), 1)
        self.assertEqual(self.git.commit(f"refs/heads/{SOURCE}"), source)
        self.assertFalse(any((self.root / "build/ripple").glob("export-*/")))

    def test_a_failed_build_puts_the_branch_back(self):
        source = self.generated()
        self.commit("more", {"src/a.cpp": "a2\n"})

        def build_fails(check, tree, log):
            return (passed if check.upstream else failed)(check, tree, log)

        self.assertEqual(self.run_export(push=False, runner=build_fails), 1)
        self.assertEqual(self.git.commit(f"refs/heads/{SOURCE}"), source)
        self.assertTrue(any((self.root / "build/ripple").glob("export-*/clone")))

    def test_the_classic_view_is_made_from_the_exported_source(self):
        self.commit("more", {"src/a.cpp": "a2\n"})
        with self.assertRaisesRegex(ripple.RippleError, "exists neither locally"):
            self.export("classic")
        self.assertEqual(self.export("source"), 0)
        source = self.git.commit(f"refs/heads/{SOURCE}")
        self.assertEqual(self.export("classic"), 0)
        classic = self.git.commit(f"refs/heads/{CLASSIC}")
        self.assertEqual(ripple.recorded_source(self.git, classic), source)
        self.assertEqual(git(self.root, "show", f"{CLASSIC}:src/a.cpp"), "a2")
        self.assertIn(f"from {SOURCE} ", git(self.root, "log", "-1", "--format=%s", CLASSIC))
        edges, _ = self.edges()
        self.assertEqual(edges["classic"].state, "level")
        # Source is not up to date with the generator's checkout any more.
        self.commit("and more", {"src/a.cpp": "a3\n"})
        with self.assertRaisesRegex(ripple.RippleError, "export source first"):
            self.export("classic")
        self.assertEqual(self.export("source"), 0)
        self.assertEqual(self.export("classic"), 0)
        self.assertEqual(self.git.commit(f"refs/heads/{CLASSIC}^"), classic)
        self.assertEqual(len(git(self.root, "worktree", "list").splitlines()), 1)

    def test_a_classic_push_waits_for_the_source_push(self):
        self.push(DECOMP)
        self.assertEqual(self.export("source"), 0)
        with self.assertRaisesRegex(ripple.RippleError, f"push {SOURCE} first"):
            self.export("classic", push=True)


class ConfigTests(unittest.TestCase):
    def test_the_repository_config_loads(self):
        graph = ripple.load_file(Path(__file__).resolve().parents[3])
        export = graph.edge_into(SOURCE, "export")
        self.assertEqual({c.upstream for c in export.checks}, {True, False})
        for branch, upstream in ((ENGINE, "source"), ("new-world", "engine"),
                                 ("new-world-ironfist", "new-world")):
            edge = graph.edge_into(branch, "merge")
            self.assertEqual(edge.up.key, upstream)
            self.assertTrue(edge.checks)
        for name, generator in (("classic", DECOMP), ("source-pol", "decomp-pol-2.0"),
                                ("classic-pol", "decomp-pol-2.0")):
            edge = graph.edge_into(name, "export")
            self.assertEqual(graph.generator(edge).ref, generator)
            self.assertTrue(edge.checks)
        with self.assertRaisesRegex(ripple.RippleError, "nothing is carried to decomp-pol-2.0"):
            graph.edge_into("decomp-pol-2.0", "merge")
        with self.assertRaisesRegex(ripple.RippleError, "by export, not merge"):
            graph.edge_into(SOURCE, "merge")

    def test_refusals(self):
        two = '[branch.a]\nref = "a"\n[branch.b]\nref = "b"\n[[edge]]\nfrom = "a"\nto = "b"\n'
        with self.assertRaisesRegex(ripple.RippleError, "kind"):
            ripple.load(two + 'kind = "copy"\n')
        with self.assertRaisesRegex(ripple.RippleError, "only an export"):
            ripple.load(two + 'kind = "merge"\n[[edge.check]]\nname = "x"\nrun = ["true"]\n'
                              'where = "upstream"\n')
        with self.assertRaisesRegex(ripple.RippleError, "planned"):
            ripple.load('[branch.a]\n')
        with self.assertRaisesRegex(ripple.RippleError, "planned"):
            ripple.load(CONFIG).edge_into("ironfist", "merge")

    def test_a_result_check_does_not_see_this_shell(self):
        log = ripple.Log(Lines())
        with tempfile.TemporaryDirectory() as tree, \
                unittest.mock.patch.dict("os.environ", {"HOMM2_DIR": "/somewhere"}), \
                contextlib.redirect_stdout(io.StringIO()):
            command = ("sh", "-c", 'test -z "${HOMM2_DIR:-}"')
            fresh = ripple.run_check(ripple.Check("x", command), Path(tree), log)
            here = ripple.run_check(ripple.Check("x", command, upstream=True), Path(tree), log)
        self.assertEqual((fresh.state, here.state), ("passed", "failed"))


if __name__ == "__main__":
    unittest.main()
