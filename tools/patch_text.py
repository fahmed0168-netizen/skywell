p = 'src/app/main.cpp'
lines = open(p).read().split('\n')

# inside runShots only: read the framebuffer BEFORE swapping. Reading after SwapBuffers gives an
# undefined back buffer, which is why the HUD line looked doubled in the captures.
start = next(i for i, l in enumerate(lines) if l.startswith('static int runShots'))
end = next(i for i, l in enumerate(lines) if l.startswith('static int runInputTest'))
out = []
i = 0
moved = 0
while i < len(lines):
    l = lines[i]
    if start <= i < end and l.strip() == 'app.plat->swap();' and i + 2 < end:
        # look ahead: shotName then screenshot, or screenshot then shotName
        j = i + 1
        while j < end and j < i + 4 and 'screenshot' not in lines[j]:
            j += 1
        if j < end and j < i + 4 and 'screenshot' in lines[j]:
            block = lines[i + 1:j + 1]
            out.extend(block)
            out.append(l)
            i = j + 1
            moved += 1
            continue
    out.append(l)
    i += 1
open(p, 'w').write('\n'.join(out))
print('swapped screenshot/swap order at', moved, 'capture sites')

# the tutorial line goes away for good once the player has jumped and flipped once
p = 'src/app/app.h'
s = open(p).read()
s = s.replace("  float hintTimer = 0.0f;", "  float hintTimer = 0.0f;\n  bool  hintDone = false;   // the centre tutorial line is gone for good once it has been earned")
open(p, 'w').write(s)

p = 'src/app/app.cpp'
s = open(p).read()
s = s.replace("  if(hintTimer > 0.0f) hintTimer -= dt;",
              "  if(hintTimer > 0.0f) hintTimer -= dt;\n  // the tutorial line is not furniture: once the player has jumped and flipped, it goes away\n  if(!hintDone && player.jumps >= 1 && player.flips >= 1){\n    hintDone = true;\n    hintTimer = 0.0f;\n    logLine(\"[hint] jump and backflip both performed, tutorial line retired\");\n  }")
open(p, 'w').write(s)

p = 'src/app/render.cpp'
s = open(p).read()
s = s.replace("    if(app.hintTimer > 0.0f && app.state == ST_PLAY){",
              "    if(app.hintTimer > 0.0f && !app.hintDone && app.state == ST_PLAY){")
open(p, 'w').write(s)
print('hint retirement patched')
