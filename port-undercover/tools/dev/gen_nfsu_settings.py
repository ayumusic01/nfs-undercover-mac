# Writes mods/core/nfsu/mod.toml's [settings] from the table below (English + Russian, detailed hints).
# Existing Chinese translations (label_zh/help_zh/choices_zh) are carried over for unchanged keys.
import json, re, sys
S = []
def add(key, typ, default, apply, group, label, label_ru, help, help_ru, choices=None, choices_ru=None, mn=None, mx=None,
        step=None, unit=None):
    S.append(dict(key=key, typ=typ, default=default, apply=apply, group=group, label=label, label_ru=label_ru,
                  help=help, help_ru=help_ru, choices=choices, choices_ru=choices_ru, mn=mn, mx=mx, step=step, unit=unit))
exec(open(sys.argv[1], encoding="utf-8").read())
def q(s):
    # the kit's TOML reader takes no escapes: a double quote or backslash inside a text rejects the whole mod
    assert '"' not in s and "\\" not in s, s
    return json.dumps(s, ensure_ascii=False)
lines = []
for s in S:
    parts = [f'type = {q(s["typ"])}', f'default = {str(s["default"]).lower() if s["typ"]=="bool" else s["default"]}']
    if s["typ"] == "int":
        parts += [f'min = {s["mn"]}', f'max = {s["mx"]}']
        if s["step"]:
            parts += [f'step = {s["step"]}']
        if s["unit"]:
            parts += [f'unit = {q(s["unit"])}']
        if s["choices"]:
            assert s["choices"].count("|") == s["mx"] - s["mn"] == s["choices_ru"].count("|"), s["key"]
            parts += [f'choices = {q(s["choices"])}', f'choices_ru = {q(s["choices_ru"])}']
    parts += [f'apply = {q(s["apply"])}', f'label = {q(s["label"])}', f'label_ru = {q(s["label_ru"])}',
              f'group = {q(s["group"])}', f'help = {q(s["help"])}', f'help_ru = {q(s["help_ru"])}']
    assert len(s["help"].encode()) <= 1200 and len(s["help_ru"].encode()) <= 2400, s["key"]
    lines.append(f'{s["key"]} = {{ ' + ", ".join(parts) + " }")
p = "mods/core/nfsu/mod.toml"
t = open(p, encoding="utf-8").read()
old_zh, old_en = {}, {}
for row in t.splitlines():
    m = re.match(r'^([a-z0-9_]+) = \{ (.*) \}$', row)
    if m:
        f = dict(re.findall(r'([a-z_]+) = "([^"]*)"', m.group(2)))
        old_zh[m.group(1)] = {k: v for k, v in f.items() if k.endswith("_zh")}
        old_en[m.group(1)] = (f.get("label"), f.get("help"), f.get("choices"))
for i, s in enumerate(S):
    prev = old_zh.get(s["key"], {})
    if (prev.get("label_zh") and prev.get("help_zh") and
            old_en.get(s["key"]) == (s["label"], s["help"], s.get("choices"))):
        lines[i] += f', label_zh = {q(prev["label_zh"])}, help_zh = {q(prev["help_zh"])}'
        if "choices" in s and prev.get("choices_zh"):
            lines[i] += f', choices_zh = {q(prev["choices_zh"])}'
head = t[:t.index("\n[settings]\n") + 1]
open(p, "w", encoding="utf-8").write(head + "[settings]\n" + "\n".join(lines) + "\n")
print(len(S), "settings written")
