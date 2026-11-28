# Documentation development (outside the human manual)

The official CyDoc dependency is pinned at
`9837f815cdaa67e3206f68e15d04f4700f040dbf`, version 0.2.0. Its unmodified
`npm pack` archive and native helper are in `ThirdParty/CyDoc` with SHA-256 hashes.
The source workspace is `.CyDocBuild`, the distributable directory is
`Documentation`. No content is imported from repository READMEs, AI instructions,
history, migration records or source trees.

From the application root, using Python 3.11+ and Node.js 22+:

```text
npm --prefix .CyDocBuild ci --omit=peer --ignore-scripts
python Tools/build_docs.py
python Tests/DocumentationTests.py
python Tools/check_pages_export.py Documentation
```

`Tools/build_docs.py` and `Tools/sync_cydoc.py` are compatibility entry points;
their implementations and the npm lockfile belong to this authoring workspace.
The updater is `.CyDocBuild/sync_dependency.py`. It refreshes only from a clean
isolated checkout of the explicit pinned revision. Do not alter library bundles.
Compare the snapshot SHA as well as the npm version. A refresh requires
regenerating the lockfile and running npm ci. Read the pinned package's
`ai/README.md`, `ai/UPDATE.md`, `ai/INTEGRATION.md` and `ai/AUTHORING.md` before
changing the integration. Public package exports and declarations are authoritative.

Existing user guide IDs, section/media anchors and aliases are retained in
`route-contract.json` and checked against each export. Five section pages and six public
API groups provide a tree; each operation is a child of its relevant group.
Legacy source/archive page IDs redirect to the home page rather than exposing
the former internal content. The source `cydoc.config.json` is usable with the
official CLI; the build wrapper writes a temporary sibling config to select the
current product version and a clean staging export. `cydoc check` writes output.

Both languages are complete. English guide revisions are canonical body hashes;
French sourceRevision values record reviewed counterparts. Update them
only after translating changed meaning. The API adapter uses CyDoc's documented
`cydoc/api-import` entry point and a neutral structured input from CyTool.json;
it writes Markdown inputs with parent metadata before the official CLI compiles
them. `api-fr.json` holds all translated prose, including schema descriptions.
`api-revisions.json` pins the reviewed contract. A contract change blocks the
build until the translation and its fingerprint are deliberately reviewed.
Only short public call signatures and schemas are included, never implementation
bodies, sourceIndex/source listings or source-directory copies.

The image module supports the three actual screenshots. Flow diagrams are
compiled SVG with translated descriptions and a generated text alternative;
the 0.2.0 reader enlarges them in its own window. The illustrative tile grid is
a local SVG. GPU dependency graphs are explained beside the actual application
screenshot; no synthetic interactive measurement graph is added. Gallery, video,
GIF, graph and mesh add no justified reader here; Three.js is omitted. The
application logo is local. Minimal controls retain keyboard and touch access.
`host.js` is the application-owned preference/legacy-fragment adapter; it does
not rewrite the reader interface. Flat `previous`/`next` metadata defines explicit
analysis, recording, Quest and reference paths independently of the page tree.
Tutorial steps use `result` and `troubleshooting`; illustrated guides explicitly
retain `kind: guide` so search filters remain useful. The build adds the local-only CSP, dependency
notices, app-specific DocAI sidecar text and an export hash manifest from source
inputs automatically. Do not repair generated files by hand.

CMake copies the whole Documentation tree beside the EXE; Android packages it
under assets/Documentation. Help/F1 and contextual routes open Documentation.html
directly. The release packager includes the complete directory in desktop and
plugin archives. It excludes this authoring workspace and no longer includes the
repository's internal Docs tree as a second manual. AI SDK source/dependency files
remain a separate runtime deliverable and never enter the reader's search.

For GitHub Pages, `python Tools/build_docs.py --pages` stages only the checked
manual under `.CyDocBuild/work/pages`. Its generated index compatibility redirect
preserves former README fragments and query strings; Documentation.html remains
the actual reader. The application showcase also links directly to that entry.
Local build/check commands do not run GitHub Actions or publish anything.

Optional real-browser QA uses a separately installed playwright-core development
dependency; no browser package is distributed with the application:

```text
node Tests/DocumentationBrowser.mjs <playwright-core/index.mjs> <browser-executable>
```

Keep test outputs and screenshots in work/, and useful private notes in internal/.
The previous integration/manual records are retained here as history only.
