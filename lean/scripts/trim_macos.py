#!/usr/bin/env python3
"""Trim a macdeployqt-produced Hyperion Lean .app to the modules it actually uses.

Removes unused Qt Quick Controls styles, dialogs, particles, widgets, etc., and
prunes QML module trees not imported by lean/qml/main.qml.
"""

import os
import shutil
import subprocess
import sys


def deps(path: str) -> list[str]:
    out = subprocess.check_output(["otool", "-L", path], text=True)
    return [line.strip().split(" ")[0] for line in out.splitlines()[1:]]


def resolve(contents: str, dep: str) -> str | None:
    if "/Frameworks/" in dep:
        top = dep.split("/Frameworks/", 1)[1].split("/", 1)[0]
        p = os.path.join(contents, "Frameworks", top)
        if os.path.isdir(p) and top.endswith(".framework"):
            base = top[: -len(".framework")]
            for rel in (f"Versions/A/{base}", base):
                cand = os.path.join(p, rel)
                if os.path.exists(cand):
                    return cand
        if os.path.exists(p):
            return p
    if dep.startswith("@rpath/"):
        top = dep.split("/")[1]
        if top.endswith(".framework"):
            base = top[: -len(".framework")]
            cand = os.path.join(contents, "Frameworks", top, "Versions", "A", base)
            if os.path.exists(cand):
                return cand
        cand = os.path.join(contents, "Frameworks", top)
        if os.path.exists(cand):
            return cand
    return None


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <path/to/hyperion-lean.app>")
    app = os.path.abspath(sys.argv[1])
    contents = os.path.join(app, "Contents")
    if not os.path.isdir(contents):
        raise SystemExit(f"not an app bundle: {app}")

    size_before = subprocess.check_output(["du", "-sk", app], text=True).split()[0]

    keep = [
        "MacOS/hyperion-lean",
        "PlugIns/platforms/libqcocoa.dylib",
        "PlugIns/quick/libqtquick2plugin.dylib",
        "PlugIns/quick/libquickwindowplugin.dylib",
        "PlugIns/quick/libqmlplugin.dylib",
        "PlugIns/quick/libmodelsplugin.dylib",
        "PlugIns/quick/libworkerscriptplugin.dylib",
    ]
    seen: set[str] = set()
    queue = list(keep)
    while queue:
        rel = queue.pop()
        if rel in seen:
            continue
        path = os.path.join(contents, rel)
        if not os.path.isfile(path):
            continue
        seen.add(rel)
        for dep in deps(path):
            resolved = resolve(contents, dep)
            if resolved:
                relp = os.path.relpath(resolved, contents)
                if relp not in seen:
                    queue.append(relp)

    # Keep only needed top-level frameworks/dylibs.
    keep_tops = {p.split("/")[1] for p in seen if p.startswith("Frameworks/")}
    fw_dir = os.path.join(contents, "Frameworks")
    if os.path.isdir(fw_dir):
        for name in os.listdir(fw_dir):
            if name not in keep_tops:
                p = os.path.join(fw_dir, name)
                shutil.rmtree(p) if os.path.isdir(p) else os.unlink(p)

    # Keep only needed plugin binaries.
    keep_plugins = {p for p in seen if p.startswith("PlugIns/")}
    plug_dir = os.path.join(contents, "PlugIns")
    if os.path.isdir(plug_dir):
        for root, dirs, files in os.walk(plug_dir, topdown=False):
            for f in files:
                full = os.path.join(root, f)
                rel = os.path.relpath(full, contents)
                if rel not in keep_plugins:
                    os.unlink(full)
            for d in dirs:
                dp = os.path.join(root, d)
                if not os.listdir(dp):
                    os.rmdir(dp)

    # Prune QML module tree to QtQuick core + Window, QtQml core + Models/WorkerScript.
    qml_root = os.path.join(contents, "Resources", "qml")
    if os.path.isdir(qml_root):
        keep_qml = {
            "QML",
            "QtQml",
            "QtQuick",
            os.path.join("QtQuick", "Window"),
            os.path.join("QtQml", "Models"),
            os.path.join("QtQml", "WorkerScript"),
        }
        for name in os.listdir(qml_root):
            p = os.path.join(qml_root, name)
            if name not in ("QML", "QtQml", "QtQuick"):
                shutil.rmtree(p) if os.path.isdir(p) else os.unlink(p)
        for root, dirs, files in os.walk(qml_root, topdown=False):
            rel = os.path.relpath(root, qml_root)
            if rel == ".":
                continue
            if rel not in keep_qml:
                # remove only subdirectories of kept modules, never kept modules themselves
                parent = os.path.dirname(rel)
                if parent in keep_qml or (parent == "." and rel not in keep_qml):
                    if rel not in keep_qml:
                        shutil.rmtree(root, ignore_errors=True)

    size_after = subprocess.check_output(["du", "-sk", app], text=True).split()[0]
    print(f"trimmed {app}: {int(size_before)/1024:.1f} MiB -> {int(size_after)/1024:.1f} MiB")
    print(f"kept frameworks: {sorted(keep_tops)}")
    print(f"kept plugins: {sorted(keep_plugins)}")


if __name__ == "__main__":
    main()
