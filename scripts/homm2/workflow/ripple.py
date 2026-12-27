"""homm2 ripple - carry a change outward through the repository's branches.

    homm2 ripple [status] [--fetch] [--json]
    homm2 ripple export [BRANCH] [--push] [--fetch]
    homm2 ripple merge BRANCH [--push] [--fetch]

Reconstruct the original on decomp. Improve the C++ on engine while keeping
the original behavior. Use new-world for large refactors and other systems.
config/branches.toml describes how changes travel downstream:

* export (decomp -> source -> classic): `homm2 clean --publish` adds a
  generated commit on top of the branch, recording the commit it was made from
  as `Source-Commit:`. Decomp has to be byte-exact before it becomes source,
  and a fresh clone of the result has to build;
* merge (source -> engine -> new-world -> new-world-ironfist): each branch
  merges its immediate upstream and runs its own checks;
* none (decomp -- Price of Loyalty): reported, never acted on.

`status` prints one line per edge: whether the downstream branch has
everything from upstream, and what it lacks. Each branch is compared on the
newer of its local and `origin` tips, and the branch table says where the two
differ. Exit 0 when everything is level, 1 when something is behind or not
pushed, 2 on an error.

The other commands do one edge's step in a checkout under build/ripple/ and
print what they did. A conflict or a failed check stops them (exit 1) with the
checkout left in place; a refusal exits 2. Pushes are plain fast-forwards,
never forced, and only after the edge's checks passed in the same run.
"""
from __future__ import annotations

import argparse
import datetime
import json
import os
from dataclasses import dataclass, field
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tomllib

from homm2.core.paths import REPO
from homm2.core.usage import logged

CONFIG = "config/branches.toml"
KINDS = ("export", "merge", "none")
SOURCE_COMMIT = re.compile(r"^Source-Commit: ([0-9a-f]{40})$", re.M)
SCRATCH = "build/ripple"
# Variables a check keeps; everything else (the build shell's toolchain,
# Wine prefix and compiler variables) would make it test this checkout's
# environment rather than a fresh clone's.
CHECK_ENV = ("HOME", "USER", "LOGNAME", "LANG", "LC_ALL", "TERM", "TZ", "NIX_PATH",
             "NIX_REMOTE", "NIX_SSL_CERT_FILE", "SSL_CERT_FILE", "XDG_RUNTIME_DIR",
             "XDG_CACHE_HOME", "CMAKE_BUILD_PARALLEL_LEVEL")


class RippleError(Exception):
    """A refusal or failure that stops the command before it acts (exit 2)."""


# ------------------------------------------------------------------ the graph

@dataclass(frozen=True)
class Branch:
    key: str
    ref: str | None          # None while planned
    about: str = ""

    @property
    def planned(self) -> bool:
        return self.ref is None


@dataclass(frozen=True)
class Check:
    name: str
    run: tuple[str, ...]
    upstream: bool = False   # in the upstream checkout, before anything is generated


@dataclass(frozen=True)
class Edge:
    up: Branch
    down: Branch
    kind: str
    checks: tuple[Check, ...] = ()
    note: str = ""
    clean: tuple[str, ...] = ()      # more `homm2 clean` arguments of an export
    own: tuple[str, ...] = ()        # files a merge leaves as the downstream branch has them

    @property
    def planned(self) -> bool:
        return self.up.planned or self.down.planned

    @property
    def name(self) -> str:
        return f"{self.up.key} {'--' if self.kind == 'none' else '->'} {self.down.key}"


@dataclass(frozen=True)
class Graph:
    remote: str
    branches: dict
    edges: tuple

    def branch(self, name: str) -> Branch:
        for branch in self.branches.values():
            if name in (branch.key, branch.ref):
                return branch
        raise RippleError(f"no branch {name!r} in {CONFIG} "
                          f"(known: {', '.join(b.ref or b.key for b in self.branches.values())})")

    def edge_into(self, name: str, kind: str) -> Edge:
        branch = self.branch(name)
        for edge in self.edges:
            if edge.down == branch:
                if edge.kind == "none":
                    raise RippleError(f"nothing is carried to {branch.ref}"
                                      + (f" ({edge.note})" if edge.note else ""))
                if edge.kind != kind:
                    raise RippleError(f"{branch.ref or branch.key} takes its work by {edge.kind}, "
                                      f"not {kind} (`homm2 ripple {edge.kind}`)")
                if edge.planned:
                    raise RippleError(f"{edge.name} is planned; nothing to do yet")
                return edge
        raise RippleError(f"no edge into {name!r} in {CONFIG}")

    def generator(self, edge: Edge) -> Branch:
        """The branch whose `homm2 clean` writes this export: decomp for source,
        and decomp again for the classic view made from source."""
        up = edge.up
        while into := next((e for e in self.edges if e.down == up and e.kind == "export"), None):
            up = into.up
        return up


def load(text: str) -> Graph:
    try:
        data = tomllib.loads(text)
    except tomllib.TOMLDecodeError as exc:
        raise RippleError(f"{CONFIG}: {exc}") from exc
    branches = {}
    for key, entry in data.get("branch", {}).items():
        ref, planned = entry.get("ref"), entry.get("planned", False)
        if (ref is None) != bool(planned):
            raise RippleError(f"{CONFIG}: branch {key} needs `ref` or `planned = true`")
        branches[key] = Branch(key, ref, entry.get("about", ""))
    edges = []
    for entry in data.get("edge", []):
        try:
            up, down = branches[entry["from"]], branches[entry["to"]]
        except KeyError as exc:
            raise RippleError(f"{CONFIG}: an edge names an unknown branch {exc}") from exc
        kind = entry.get("kind")
        if kind not in KINDS:
            raise RippleError(f"{CONFIG}: edge {up.key} -> {down.key} has kind {kind!r}; "
                              f"one of {', '.join(KINDS)}")
        checks = []
        for check in entry.get("check", []):
            if kind == "none":
                raise RippleError(f"{CONFIG}: a none edge has no checks")
            where = check.get("where", "result")
            if where not in ("result", "upstream"):
                raise RippleError(f"{CONFIG}: check {check['name']!r} runs in the `result` or "
                                  f"the `upstream` checkout, not {where!r}")
            if where == "upstream" and kind != "export":
                raise RippleError(f"{CONFIG}: only an export checks its upstream")
            checks.append(Check(check["name"], tuple(check["run"]), where == "upstream"))
        if "clean" in entry and kind != "export":
            raise RippleError(f"{CONFIG}: `clean` belongs to an export edge, not {kind}")
        if "own" in entry and kind != "merge":
            raise RippleError(f"{CONFIG}: `own` belongs to a merge edge, not {kind}")
        edges.append(Edge(up, down, kind, tuple(checks), entry.get("note", ""),
                          tuple(entry.get("clean", ())), tuple(entry.get("own", ()))))
    return Graph(data.get("remote", "origin"), branches, tuple(edges))


def load_file(root: Path) -> Graph:
    path = root / CONFIG
    if not path.is_file():
        raise RippleError(f"{path} is missing")
    return load(path.read_text())


# ------------------------------------------------------------------ git

class Git:
    def __init__(self, root: Path):
        self.root = Path(root)

    def run(self, *argv: str, cwd: Path | None = None, check: bool = True,
            input: str | None = None) -> subprocess.CompletedProcess:
        done = subprocess.run(("git", *argv), cwd=cwd or self.root, text=True, input=input,
                              capture_output=True)
        if check and done.returncode:
            raise RippleError(f"git {' '.join(argv)} failed: "
                              f"{(done.stderr or done.stdout).strip()}")
        return done

    def out(self, *argv: str, cwd: Path | None = None) -> str:
        return self.run(*argv, cwd=cwd).stdout.strip()

    def commit(self, ref: str) -> str | None:
        done = self.run("rev-parse", "--verify", "-q", f"{ref}^{{commit}}", check=False)
        return done.stdout.strip() or None

    def is_ancestor(self, ancestor: str, descendant: str) -> bool:
        return self.run("merge-base", "--is-ancestor", ancestor, descendant,
                        check=False).returncode == 0

    def merge_base(self, a: str, b: str) -> str | None:
        return self.run("merge-base", a, b, check=False).stdout.strip() or None

    def count(self, *revs: str) -> int:
        return int(self.out("rev-list", "--count", *revs))

    def subject(self, commit: str) -> str:
        return self.out("log", "-1", "--format=%s", commit)

    def checked_out(self, ref: str) -> Path | None:
        current = None
        for line in self.out("worktree", "list", "--porcelain").splitlines():
            if line.startswith("worktree "):
                current = Path(line.split(" ", 1)[1])
            elif line == f"branch refs/heads/{ref}":
                return current
        return None

    def common_dir(self) -> Path:
        return Path(self.out("rev-parse", "--path-format=absolute", "--git-common-dir"))


def short(commit: str | None) -> str:
    return commit[:9] if commit else "-"


def fetch(git: Git, graph: Graph, branches) -> None:
    """Update the remote-tracking refs of `branches` that exist on the remote."""
    refs = [b.ref for b in branches if not b.planned]
    listed = git.run("ls-remote", "--heads", graph.remote, *refs, check=False)
    if listed.returncode:
        raise RippleError(f"git ls-remote {graph.remote} failed: {listed.stderr.strip()}")
    present = {line.split("\t", 1)[1].removeprefix("refs/heads/")
               for line in listed.stdout.splitlines() if "\t" in line}
    spec = [f"+refs/heads/{ref}:refs/remotes/{graph.remote}/{ref}" for ref in refs
            if ref in present]
    if not spec:
        return
    done = git.run("fetch", "-q", graph.remote, *spec, check=False)
    if done.returncode:
        raise RippleError(f"git fetch {graph.remote} failed: {done.stderr.strip()}")


@dataclass(frozen=True)
class Tip:
    """A branch's local and remote-tracking commits."""
    branch: Branch
    local: str | None
    remote: str | None
    ahead: int = 0               # local commits the remote lacks
    behind: int = 0              # remote commits the local lacks

    @property
    def commit(self) -> str | None:
        """The newer side when one contains the other; local when they diverged."""
        if self.local is None or self.remote is None:
            return self.local or self.remote
        return self.remote if self.ahead == 0 else self.local

    @property
    def unpushed(self) -> bool:
        return self.local is not None and (self.remote is None or self.ahead > 0)

    def relation(self) -> str:
        if self.local is None and self.remote is None:
            return "missing"
        if self.local is None:
            return "origin only"
        if self.remote is None:
            return "local only (not pushed)"
        if self.ahead == self.behind == 0:
            return "level with origin"
        if self.behind == 0:
            return f"local {self.ahead} ahead of origin (not pushed)"
        if self.ahead == 0:
            return f"local {self.behind} behind origin"
        return f"local and origin diverged ({self.ahead} ahead, {self.behind} behind)"


def tip(git: Git, graph: Graph, branch: Branch) -> Tip:
    local = git.commit(f"refs/heads/{branch.ref}")
    remote = git.commit(f"refs/remotes/{graph.remote}/{branch.ref}")
    if local and remote and local != remote:
        return Tip(branch, local, remote, git.count(local, f"^{remote}"),
                   git.count(remote, f"^{local}"))
    return Tip(branch, local, remote)


# ------------------------------------------------------------------ status

@dataclass
class EdgeStatus:
    edge: Edge
    state: str                   # level, behind, planned, reported
    summary: str
    detail: list = field(default_factory=list)
    data: dict = field(default_factory=dict)


def recorded_source(git: Git, commit: str) -> str | None:
    found = SOURCE_COMMIT.findall(git.out("log", "-1", "--format=%B", commit))
    return found[-1] if found else None


def export_status(git: Git, edge: Edge, up: str, down: Tip) -> EdgeStatus:
    def describe(commit: str) -> tuple[bool, str, dict]:
        recorded = recorded_source(git, commit)
        data = {"source": commit, "records": recorded}
        name = f"{edge.down.key} {short(commit)}"
        if recorded is None:
            return False, f"{name} records no Source-Commit (not generated)", data
        if recorded == up:
            return True, f"{name} records {edge.up.key} {short(up)}, the tip", data
        if git.commit(recorded) and git.is_ancestor(recorded, up):
            data["behind"] = git.count(up, f"^{recorded}")
            return False, (f"{name} records {edge.up.key} {short(recorded)}; "
                           f"{edge.up.key} {short(up)} has {data['behind']} commit(s) "
                           "since"), data
        return False, f"{name} records {short(recorded)}, which is not on {edge.up.ref}", data

    if down.commit is None:
        return EdgeStatus(edge, "behind", f"{edge.down.ref} does not exist yet")
    level, summary, data = describe(down.commit)
    result = EdgeStatus(edge, "level" if level else "behind", summary, data=data)
    if down.remote and down.remote != down.commit:
        _, remote, data = describe(down.remote)
        result.detail.append(f"pushed: {remote}")
        result.data["origin"] = data
    return result


def merge_status(git: Git, edge: Edge, up: str, down: Tip) -> EdgeStatus:
    if down.commit is None:
        return EdgeStatus(edge, "behind", f"{edge.down.ref} does not exist yet")
    head = down.commit
    data = {"upstream": up, "downstream": head}
    if git.is_ancestor(up, head):
        return EdgeStatus(edge, "level", f"{edge.down.key} {short(head)} contains "
                                         f"{edge.up.key} {short(up)}", data=data)
    missing = git.count(up, f"^{head}")
    data["missing"] = missing
    if git.merge_base(up, head) is None:
        data["unrelated"] = True
        return EdgeStatus(edge, "behind", f"{edge.down.key} {short(head)} shares no history "
                                          f"with {edge.up.key}; {missing} {edge.up.key} "
                                          f"commit(s) not merged", data=data)
    return EdgeStatus(edge, "behind", f"{edge.down.key} {short(head)} lacks {edge.up.key} "
                                      f"{short(up)}: {missing} {edge.up.key} commit(s) not "
                                      "merged", data=data)


def none_status(git: Git, edge: Edge, up: str, down: Tip) -> EdgeStatus:
    if down.commit is None:
        return EdgeStatus(edge, "reported", f"{edge.down.ref} does not exist")
    base = git.merge_base(up, down.commit)
    data = {"downstream": down.commit, "merge_base": base}
    if base is None:
        return EdgeStatus(edge, "reported", f"{edge.down.key} {short(down.commit)} shares no "
                                            f"history with {edge.up.key}",
                          [edge.note or "not acted on"], data=data)
    since = git.count(up, f"^{base}")
    date = git.out("log", "-1", "--format=%as", base)
    data["upstream_since"] = since
    return EdgeStatus(edge, "reported",
                      f"{edge.down.key} {short(down.commit)} last shared {edge.up.key} at "
                      f"{short(base)} ({date}); {edge.up.key} has {since} commit(s) since",
                      [edge.note or "not acted on"], data=data)


STATUS = {"export": export_status, "merge": merge_status, "none": none_status}


def collect(git: Git, graph: Graph) -> tuple[list, list]:
    tips = {key: tip(git, graph, branch) for key, branch in graph.branches.items()
            if not branch.planned}
    edges = []
    for edge in graph.edges:
        if edge.planned:
            edges.append(EdgeStatus(edge, "planned", "planned"))
            continue
        up = tips[edge.up.key].commit
        if up is None:
            edges.append(EdgeStatus(edge, "missing", f"{edge.up.ref} exists neither locally "
                                                     f"nor on {graph.remote}"))
            continue
        edges.append(STATUS[edge.kind](git, edge, up, tips[edge.down.key]))
    return list(tips.values()), edges


def render(graph: Graph, tips: list, edges: list) -> list[str]:
    lines = ["branches"]
    key_width = max(len(t.branch.key) for t in tips)
    width = max(len(t.branch.ref) for t in tips)
    for t in tips:
        lines.append(f"  {t.branch.key:<{key_width}}  {t.branch.ref:<{width}}  {short(t.commit)}  "
                     f"{t.relation()}")
    planned = [b.key for b in graph.branches.values() if b.planned]
    if planned:
        lines.append(f"  planned: {', '.join(planned)}")
    lines.append("")
    lines.append("edges")
    edge_width = max((len(s.edge.name) for s in edges if s.state != "planned"), default=0)
    for result in edges:
        if result.state == "planned":
            continue
        state = result.state.upper() if result.state in ("behind", "missing") else result.state
        head = f"  {result.edge.name:<{edge_width}} {result.edge.kind:<7} {state:<10}"
        lines.append(f"{head}{result.summary}")
        for line in result.detail:
            lines.append(" " * len(head) + line)
    planned_edges = [s.edge.name for s in edges if s.state == "planned"]
    if planned_edges:
        lines.append(f"  planned: {', '.join(planned_edges)}")
    return lines


def status_exit(tips: list, edges: list) -> int:
    behind = any(s.state in ("behind", "missing") for s in edges)
    unpushed = any(t.unpushed for t in tips)
    return 1 if behind or unpushed else 0


def status(git: Git, graph: Graph, *, fetch_first: bool, as_json: bool, out=print) -> int:
    if fetch_first:
        fetch(git, graph, graph.branches.values())
    tips, edges = collect(git, graph)
    rc = status_exit(tips, edges)
    if as_json:
        out(json.dumps({
            "level": rc == 0,
            "branches": [{"key": t.branch.key, "ref": t.branch.ref, "about": t.branch.about,
                          "local": t.local, "origin": t.remote, "ahead": t.ahead,
                          "behind": t.behind, "relation": t.relation()} for t in tips]
                        + [{"key": b.key, "about": b.about, "planned": True}
                           for b in graph.branches.values() if b.planned],
            "edges": [{"from": s.edge.up.key, "to": s.edge.down.key, "kind": s.edge.kind,
                       "state": s.state, "summary": s.summary, **s.data} for s in edges],
        }, indent=2))
    else:
        for line in render(graph, tips, edges):
            out(line)
    return rc


# ------------------------------------------------------------------ checks

@dataclass(frozen=True)
class CheckResult:
    check: Check
    state: str                  # passed, failed
    detail: str = ""


def check_environment() -> dict:
    env = {key: os.environ[key] for key in CHECK_ENV if key in os.environ}
    env["PATH"] = os.pathsep.join(entry for entry in os.environ.get("PATH", "").split(os.pathsep)
                                  if entry and not entry.startswith("/nix/store/"))
    return env


def run_check(check: Check, tree: Path, log) -> CheckResult:
    """Run one check in `tree`, streaming its output. A check of the result runs
    as a fresh shell would; one of the upstream needs this shell's toolchain."""
    log(f"$ {' '.join(check.run)}  (in {tree})")
    env = None if check.upstream else check_environment()
    with subprocess.Popen(check.run, cwd=tree, env=env, text=True, errors="replace",
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as process:
        for line in process.stdout:
            log.raw(line)
        rc = process.wait()
    return CheckResult(check, "failed", f"exited {rc}") if rc else CheckResult(check, "passed")


def run_checks(edge: Edge, tree: Path, log, runner, *, upstream: bool = False) -> bool:
    results = [runner(check, tree, log) for check in edge.checks if check.upstream == upstream]
    for result in results:
        log(f"check {result.check.name}: {result.state}"
            + (f" ({result.detail})" if result.detail else ""))
    return all(result.state != "failed" for result in results)


# ------------------------------------------------------------------ reporting

def _say(line: str) -> None:
    print(line, flush=True)     # before any child's output


class Log:
    """Lines to the terminal and, once a run directory exists, to its log."""

    def __init__(self, out=_say):
        self.out, self.stream = out, None

    def to(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        self.stream = path.open("a", buffering=1)

    def __call__(self, message: str) -> None:
        self.out(f"[ripple] {message}")
        if self.stream:
            self.stream.write(f"{datetime.datetime.now():%H:%M:%S} [ripple] {message}\n")

    def raw(self, line: str) -> None:
        sys.stdout.write(line)
        sys.stdout.flush()
        if self.stream:
            self.stream.write(line)

    def close(self) -> None:
        if self.stream:
            self.stream.close()


def _stamp() -> str:
    return datetime.datetime.now().strftime("%Y%m%d-%H%M%S")


# ------------------------------------------------------------------ pushing

def push_fast_forward(git: Git, graph: Graph, branch: Branch, log) -> None:
    """Push the local branch to the remote, only as a fast-forward."""
    fetch(git, graph, [branch])
    local = git.commit(f"refs/heads/{branch.ref}")
    remote = git.commit(f"refs/remotes/{graph.remote}/{branch.ref}")
    if local is None:
        raise RippleError(f"no local {branch.ref} to push")
    if remote == local:
        log(f"{graph.remote} {branch.ref} is already {short(local)}")
        return
    if remote and not git.is_ancestor(remote, local):
        raise RippleError(f"refusing to push {branch.ref}: {graph.remote}'s {short(remote)} is "
                          f"not an ancestor of {short(local)} (not a fast-forward)")
    done = git.run("push", "-q", graph.remote, f"refs/heads/{branch.ref}:refs/heads/{branch.ref}",
                   check=False)
    if done.returncode:
        raise RippleError(f"git push {graph.remote} {branch.ref} failed: {done.stderr.strip()}")
    log(f"pushed {branch.ref} {short(remote)}..{short(local)} to {graph.remote}")


def require_published(git: Git, graph: Graph, branch: Branch, commit: str, why: str) -> None:
    remote = git.commit(f"refs/remotes/{graph.remote}/{branch.ref}")
    if remote is None or not git.is_ancestor(commit, remote):
        raise RippleError(f"{branch.ref} {short(commit)} is not on {graph.remote} yet; {why}")


# ------------------------------------------------------------------ export

def generate_and_publish(tools: Path, out: Path, branch: str, arguments, log) -> None:
    """`homm2 clean --out OUT --publish BRANCH ...` of the checkout `tools`."""
    command = ["--out", str(out), "--publish", branch, *arguments]
    log(f"$ homm2 clean {' '.join(command)}  (in {tools})")
    env = dict(os.environ, HOMM2_DIR=str(tools), PYTHONPATH=str(tools / "scripts"))
    done = subprocess.run([sys.executable, "-m", "homm2.clean.clean_source", *command],
                          cwd=tools, env=env)
    if done.returncode:
        raise RippleError(f"homm2 clean exited {done.returncode}")


def catch_up(git: Git, graph: Graph, branch: Branch, log) -> str | None:
    """The local `branch`, first brought up to the remote's when it is missing
    or behind, so that a generated commit always lands on the published ones."""
    holder = git.checked_out(branch.ref)
    if holder is not None:
        raise RippleError(f"{branch.ref} is checked out at {holder}; switch that checkout to "
                          "another branch first")
    local = git.commit(f"refs/heads/{branch.ref}")
    remote = git.commit(f"refs/remotes/{graph.remote}/{branch.ref}")
    if remote is None or local == remote or (local and git.is_ancestor(remote, local)):
        return local
    if local and not git.is_ancestor(local, remote):
        raise RippleError(f"local {branch.ref} {short(local)} and {graph.remote}'s "
                          f"{short(remote)} diverged; the export would not be a fast-forward")
    git.run("update-ref", f"refs/heads/{branch.ref}", remote, local or "")
    log(f"local {branch.ref} is {graph.remote}'s {short(remote)} (was {short(local)})")
    return remote


def require_clean(git: Git, when: str) -> None:
    if git.out("status", "--porcelain"):
        raise RippleError(f"refusing to export from a dirty checkout ({when})")


def branch_checkout(git: Git, branch: Branch, path: Path) -> Path:
    """`branch`, checked out here or for this run at `path`."""
    if git.checked_out(branch.ref) == git.root:
        require_clean(git, "commit or remove the changes first")
        return git.root
    git.run("worktree", "add", "-q", str(path), branch.ref)
    return path


def export(root: Path, graph: Graph, name: str, *, push: bool, fetch_first: bool, log,
           generate=generate_and_publish, runner=run_check) -> int:
    edge = graph.edge_into(name, "export")
    generator = graph.generator(edge)
    git = Git(root)
    if push or fetch_first:
        fetch(git, graph, dict.fromkeys((generator, edge.up, edge.down)))
    if any(check.upstream for check in edge.checks) and git.checked_out(edge.up.ref) != root:
        current = git.run("symbolic-ref", "-q", "--short", "HEAD", check=False).stdout.strip()
        raise RippleError(f"export {edge.down.key} checks a checkout of {edge.up.ref}; this one "
                          f"is on {current or 'a detached HEAD'}")
    for branch in dict.fromkeys((generator, edge.up)):
        if git.checked_out(branch.ref) != root:
            catch_up(git, graph, branch, log)
    head = git.commit(f"refs/heads/{edge.up.ref}")
    if head is None:
        raise RippleError(f"{edge.up.ref} exists neither locally nor on {graph.remote}")
    if push:
        require_published(git, graph, edge.up, head, f"push {edge.up.ref} first")
    before = catch_up(git, graph, edge.down, log)
    target = f"refs/heads/{edge.down.ref}"
    run_dir = root / SCRATCH / f"export-{edge.down.key}-{_stamp()}"
    log.to(run_dir.with_suffix(".log"))
    arguments = list(edge.clean)
    try:
        tools = branch_checkout(git, generator, run_dir / "tools")
        if edge.up != generator:
            made_by = git.commit(f"refs/heads/{generator.ref}")
            if recorded_source(git, head) != made_by:
                raise RippleError(f"{edge.up.ref} {short(head)} is not the export of "
                                  f"{generator.ref} {short(made_by)}; export {edge.up.key} first")
            upstream = branch_checkout(git, edge.up, run_dir / "upstream")
            arguments = [argument.replace("{upstream}", str(upstream)) for argument in arguments]
            arguments += ["--publish-parent", made_by]
        if not run_checks(edge, root, log, runner, upstream=True):
            log(f"FAILED: {edge.up.ref} {short(head)} did not pass its checks; nothing was "
                f"generated; log {run_dir.with_suffix('.log')}")
            return 1
        if tools == root:
            require_clean(git, "the checks changed files; commit them first")
        generate(tools, run_dir / "tree", edge.down.ref, arguments, log)
    finally:
        for made in ("tools", "upstream"):
            if (run_dir / made).exists():
                git.run("worktree", "remove", "--force", str(run_dir / made))
    after = git.commit(target)
    if after is None:
        raise RippleError(f"the export left no {edge.down.ref}")
    if recorded_source(git, after) != head:
        raise RippleError(f"{edge.down.ref} {short(after)} does not record {short(head)}")
    log(f"{edge.down.ref} is {short(after)}" + (" (unchanged)" if after == before else
                                                f" (was {short(before)})"))
    clone = run_dir / "clone"
    git.run("clone", "-q", "--depth", "1", "--single-branch", "--branch", edge.down.ref,
            f"file://{git.common_dir()}", str(clone))
    if not run_checks(edge, clone, log, runner):
        if after != before:
            if before:
                git.run("update-ref", target, before, after)
            else:
                git.run("update-ref", "-d", target, after)
            log(f"put {edge.down.ref} back at {short(before)}; the failed export "
                f"{short(after)} is checked out in {clone}")
        log(f"FAILED: {edge.name} export of {short(head)}; log {run_dir.with_suffix('.log')}")
        return 1
    shutil.rmtree(run_dir)
    log(f"{edge.down.ref} {short(after)} passed its checks (export of {edge.up.key} "
        f"{short(head)})")
    if push:
        push_fast_forward(git, graph, edge.down, log)
    else:
        log(f"local only; `homm2 ripple export {edge.down.key} --push` pushes it")
    return 0


# ------------------------------------------------------------------ worktrees

def operation_in_progress(git: Git, tree: Path) -> str | None:
    for name, what in (("MERGE_HEAD", "a merge"), ("CHERRY_PICK_HEAD", "a cherry-pick"),
                       ("rebase-merge", "a rebase"), ("rebase-apply", "a rebase or am")):
        if Path(git.out("rev-parse", "--path-format=absolute", "--git-path", name,
                        cwd=tree)).exists():
            return what
    return None


def downstream_checkout(git: Git, graph: Graph, branch: Branch, path: Path, log) -> Path:
    """`path`, a worktree with the local `branch` checked out and not behind the
    remote: created (and the local branch from the remote's when missing), or
    reused when an earlier run left it there clean."""
    holder = git.checked_out(branch.ref)
    if holder is not None and holder.resolve() != path.resolve():
        raise RippleError(f"{branch.ref} is checked out at {holder}; switch that checkout to "
                          "another branch first")
    local = git.commit(f"refs/heads/{branch.ref}")
    remote = git.commit(f"refs/remotes/{graph.remote}/{branch.ref}")
    if holder is not None:
        busy = operation_in_progress(git, path)
        if busy:
            raise RippleError(f"{path} is in the middle of {busy}: finish or abort it there, "
                              "then run this again")
        if git.out("status", "--porcelain", cwd=path):
            raise RippleError(f"{path} has uncommitted changes: commit or discard them there")
        log(f"reusing {path}")
    else:
        if path.exists():
            raise RippleError(f"{path} exists but is not a worktree of {branch.ref}; remove it")
        path.parent.mkdir(parents=True, exist_ok=True)
        if local is None:
            if remote is None:
                raise RippleError(f"{branch.ref} exists neither locally nor on {graph.remote}")
            git.run("worktree", "add", "-q", "-b", branch.ref, str(path),
                    f"refs/remotes/{graph.remote}/{branch.ref}")
            log(f"created local {branch.ref} from {graph.remote} at {short(remote)}")
        else:
            git.run("worktree", "add", "-q", str(path), branch.ref)
        log(f"checked out {branch.ref} in {path}")
    head = git.commit(f"refs/heads/{branch.ref}")
    if remote and not git.is_ancestor(remote, head):
        if not git.is_ancestor(head, remote):
            raise RippleError(f"local {branch.ref} {short(head)} and {graph.remote}'s "
                              f"{short(remote)} diverged; reconcile them first")
        git.run("merge", "-q", "--ff-only", remote, cwd=path)
        log(f"fast-forwarded local {branch.ref} to {graph.remote}'s {short(remote)}")
    return path


def remove_checkout(git: Git, path: Path, log) -> None:
    git.run("worktree", "remove", str(path))
    log(f"removed {path}")


def conflicted(git: Git, tree: Path) -> list[str]:
    return git.out("diff", "--name-only", "--diff-filter=U", cwd=tree).splitlines()


def keep_own(git: Git, edge: Edge, up: str, tree: Path, log) -> None:
    """Undo what an unfinished merge did to the files in `edge.own`. Git can also
    merge such a file without a conflict, and then it has parts of both."""
    for path in edge.own:
        if git.run("cat-file", "-e", f"HEAD:{path}", cwd=tree, check=False).returncode:
            continue
        changed = git.out("diff", "--name-only", f"HEAD...{up}", "--", path, cwd=tree)
        git.run("checkout", "HEAD", "--", path, cwd=tree)
        if changed:
            log(f"{edge.down.ref} keeps its own {path}; {edge.up.ref} changed it, so look "
                "whether something applies here too")


# ------------------------------------------------------------------ merge

def merge(root: Path, graph: Graph, name: str, *, push: bool, fetch_first: bool, log,
          runner=run_check) -> int:
    edge = graph.edge_into(name, "merge")
    git = Git(root)
    if push or fetch_first:
        fetch(git, graph, [edge.up, edge.down])
    up = tip(git, graph, edge.up).commit
    if up is None:
        raise RippleError(f"{edge.up.ref} exists neither locally nor on {graph.remote}")
    if push:
        require_published(git, graph, edge.up, up, f"push {edge.up.ref} first "
                          "(ripple outward one edge at a time)")
    path = root / SCRATCH / f"merge-{edge.down.key}"
    log.to(root / SCRATCH / f"merge-{edge.down.key}-{_stamp()}.log")
    tree = downstream_checkout(git, graph, edge.down, path, log)
    head = git.commit(f"refs/heads/{edge.down.ref}")
    if git.is_ancestor(up, head):
        log(f"{edge.down.ref} {short(head)} already contains {edge.up.ref} {short(up)}")
    else:
        if git.merge_base(up, head) is None:
            raise RippleError(f"{edge.down.ref} {short(head)} shares no history with "
                              f"{edge.up.ref}; it has to be started from {edge.up.ref} once "
                              f"(by hand) before it can merge it. {path} is left checked out")
        recorded = recorded_source(git, up)
        message = (f"Merge {edge.up.ref} {short(up)} into {edge.down.ref}"
                   + (f"\n\nThe export of decomp {short(recorded)}." if recorded else ""))
        done = git.run("merge", "--no-ff", "--no-commit", "-m", message, up, cwd=tree,
                       check=False)
        if done.returncode and not conflicted(git, tree):
            raise RippleError(f"git merge failed in {tree}: "
                              f"{(done.stderr or done.stdout).strip()}")
        keep_own(git, edge, up, tree, log)
        files = conflicted(git, tree)
        if files:
            log(f"STOPPED: merging {edge.up.ref} {short(up)} into {edge.down.ref} conflicts "
                f"in {len(files)} file(s):")
            for path_name in files:
                log(f"  {path_name}")
            log(f"resolve them in {tree} and `git commit` there, then run "
                f"`homm2 ripple merge {edge.down.ref}` again for the check")
            return 1
        git.run("commit", "-q", "--no-edit", cwd=tree)
        head = git.commit(f"refs/heads/{edge.down.ref}")
        log(f"merged {edge.up.ref} {short(up)} into {edge.down.ref}: {short(head)}")
    if not run_checks(edge, tree, log, runner):
        log(f"FAILED: {edge.down.ref} {short(head)} did not pass its checks; it is local, "
            f"checked out in {tree}")
        return 1
    remove_checkout(git, tree, log)
    if push:
        push_fast_forward(git, graph, edge.down, log)
    else:
        log(f"local {edge.down.ref} is {short(head)}; `homm2 ripple merge {edge.down.ref} "
            "--push` pushes it")
    return 0


# ------------------------------------------------------------------ entry

@logged
def main(argv=None, root: Path | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0].startswith("-") and argv[0] not in ("-h", "--help"):
        argv.insert(0, "status")
    parser = argparse.ArgumentParser(prog="homm2 ripple", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("status", help="what each downstream branch lacks (exit 1 when behind)")
    p.add_argument("--fetch", action="store_true", help="fetch the branches first")
    p.add_argument("--json", action="store_true")
    p = sub.add_parser("export", help="generate BRANCH from its upstream and check it")
    p.add_argument("branch", nargs="?", default="source",
                   help="source (default), classic, source-pol or classic-pol")
    p.add_argument("--push", action="store_true", help="push BRANCH (fast-forward only)")
    p.add_argument("--fetch", action="store_true")
    p = sub.add_parser("merge", help="merge an edge's upstream tip into BRANCH and check it")
    p.add_argument("branch", help="engine to merge source, new-world to merge engine")
    p.add_argument("--push", action="store_true", help="push BRANCH (fast-forward only)")
    p.add_argument("--fetch", action="store_true")
    args = parser.parse_args(argv)
    root = Path(root or REPO).resolve()
    log = Log()
    try:
        graph = load_file(root)
        if args.command == "status":
            return status(Git(root), graph, fetch_first=args.fetch, as_json=args.json)
        if args.command == "export":
            return export(root, graph, args.branch, push=args.push, fetch_first=args.fetch,
                          log=log)
        return merge(root, graph, args.branch, push=args.push, fetch_first=args.fetch, log=log)
    except RippleError as exc:
        print(f"[ripple] ERROR: {exc}", file=sys.stderr)
        return 2
    finally:
        log.close()


if __name__ == "__main__":
    sys.exit(main())
