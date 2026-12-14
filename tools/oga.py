import re, subprocess, sys, html

pages = sys.argv[1:]
for p in pages:
    url = "https://opengameart.org/content/" + p
    r = subprocess.run(["curl", "-sS", "-m", "30", "-A", "Mozilla/5.0", url],
                       capture_output=True, text=True)
    t = r.stdout
    lic = re.findall(r"License\(s\)(.{0,900})", t, re.S)
    lic_txt = html.unescape(re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", lic[0])))[:260] if lic else "?"
    files = sorted(set(re.findall(r'href="(https://opengameart\.org/sites/default/files/[^"]+)"', t)))
    author = re.findall(r"field-name-author(.{0,400})", t, re.S)
    au = html.unescape(re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", author[0])))[:100] if author else "?"
    print("==", p)
    print("  author:", au)
    print("  license:", lic_txt)
    for f in files[:12]:
        print("  file:", f)
