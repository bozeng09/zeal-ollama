# Copyright (C) Zeal Ollama contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Create an isolated docset inside the development desktop."""
from pathlib import Path
import plistlib
import sqlite3

root = Path.home() / ".local/share/Zeal/Zeal/docsets/TranslationDemo.docset/Contents"
docs = root / "Resources/Documents"
docs.mkdir(parents=True, exist_ok=True)
(root / "Info.plist").write_bytes(plistlib.dumps({
    "CFBundleIdentifier": "translationdemo",
    "CFBundleName": "TranslationDemo",
    "DocSetPlatformFamily": "translationdemo",
    "dashIndexFilePath": "index.html",
    "isJavaScriptEnabled": False,
}))
with sqlite3.connect(root / "Resources/docSet.dsidx") as db:
    db.execute("CREATE TABLE IF NOT EXISTS searchIndex(id INTEGER PRIMARY KEY, name TEXT, type TEXT, path TEXT)")
    db.execute("INSERT OR REPLACE INTO searchIndex VALUES(1, 'VectorSize', 'Function', 'index.html')")
(docs / "index.html").write_text("""<!doctype html><meta charset="utf-8">
<title>VectorSize</title><style>
body {font: 18px/1.6 sans-serif; margin: 48px; color:#253952}
pre {padding:16px;background:#edf3fa} code {color:#23518a}
</style>
<h2>Container size</h2>
<p>Returns the number of elements in the container.</p>
<pre><code>std::vector&lt;int&gt; values = {1, 2, 3};
auto count = values.size();</code></pre>
<p>Call <code>values.size()</code> to get the current size.</p>
<p hidden>Never translate hidden text.</p>""", encoding="utf-8")
