"""Simple desktop UI for the Citu compiler (Python 3 + tkinter, no extra installs).
Run from the repo root:   python ui/citu_ui.py
"""
import glob, os, subprocess, sys, tempfile
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "citu.exe" if os.name == "nt" else "citu")
TABS = [("Output", None), ("Messages", None), ("Tokens", ".tokens"), ("AST", ".ast"),
        ("Optimized AST", ".opt.ast"), ("Symbols", ".symtab"),
        ("Assembly (1-to-1)", ".asm"), ("Assembly (optimized)", ".opt.asm")]
SAMPLE = "int32 n;\nn medalo 5;\njabtak (n > 0) shuro\n    likho(n);\n    n medalo n - 1;\nkhatam\n"


def build():
    src = os.path.join(ROOT, "src", "main.cpp")
    r = subprocess.run(["g++", "-std=c++17", "-O2", "-o", EXE, src], capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(r.stderr)


class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Citu Compiler")
        self.geometry("1150x650")
        self.level = tk.StringVar(value="-O1")
        mono = ("Consolas" if os.name == "nt" else "Courier", 11)

        bar = ttk.Frame(self); bar.pack(fill="x", padx=6, pady=4)
        ttk.Button(bar, text="Run  (Ctrl+Enter)", command=self.run).pack(side="left")
        ttk.Radiobutton(bar, text="-O1 optimized", variable=self.level, value="-O1").pack(side="left", padx=8)
        ttk.Radiobutton(bar, text="-O0 1-to-1", variable=self.level, value="-O0").pack(side="left")
        ttk.Button(bar, text="Open", command=self.open_file).pack(side="right")
        ttk.Button(bar, text="Save", command=self.save_file).pack(side="right", padx=4)
        files = sorted(glob.glob(os.path.join(ROOT, "examples", "*.citu")))
        self.examples = {os.path.basename(f): f for f in files}
        self.combo = ttk.Combobox(bar, values=list(self.examples), state="readonly", width=26)
        self.combo.set("examples..."); self.combo.pack(side="right", padx=8)
        self.combo.bind("<<ComboboxSelected>>", self.load_example)

        pane = ttk.PanedWindow(self, orient="horizontal"); pane.pack(fill="both", expand=True, padx=6, pady=4)
        self.editor = tk.Text(self, font=mono, undo=True, wrap="none")
        self.editor.insert("1.0", SAMPLE)
        pane.add(self.editor, weight=1)
        nb = ttk.Notebook(self); pane.add(nb, weight=1)
        self.views = {}
        for name, _ in TABS:
            t = tk.Text(nb, font=mono, wrap="none", state="disabled", bg="#f6f6f6")
            nb.add(t, text=name); self.views[name] = t
        self.status = ttk.Label(self, text="Ready"); self.status.pack(fill="x", padx=6)
        self.bind("<Control-Return>", lambda e: self.run())

    def show(self, name, text):
        t = self.views[name]; t.config(state="normal"); t.delete("1.0", "end")
        t.insert("1.0", text); t.config(state="disabled")

    def run(self):
        try:
            if not os.path.exists(EXE):
                self.status.config(text="Building compiler..."); self.update(); build()
            with tempfile.TemporaryDirectory() as d:
                path = os.path.join(d, "prog.citu")
                with open(path, "w") as f: f.write(self.editor.get("1.0", "end"))
                r = subprocess.run([EXE, path, self.level.get(), "--run"], capture_output=True, text=True, timeout=20)
                self.show("Output", r.stdout)
                self.show("Messages", r.stderr)
                for name, ext in TABS:
                    if ext:
                        p = os.path.join(d, "prog" + ext)
                        self.show(name, open(p).read() if os.path.exists(p) else "(not produced)")
            self.status.config(text="Finished OK" if r.returncode == 0 else "Finished with errors (exit %d) - see Messages" % r.returncode)
        except Exception as e:
            messagebox.showerror("Error", str(e))

    def load_example(self, _):
        with open(self.examples[self.combo.get()]) as f: txt = f.read()
        self.editor.delete("1.0", "end"); self.editor.insert("1.0", txt)

    def open_file(self):
        p = filedialog.askopenfilename(filetypes=[("Citu", "*.citu"), ("All", "*.*")])
        if p:
            self.editor.delete("1.0", "end"); self.editor.insert("1.0", open(p).read())

    def save_file(self):
        p = filedialog.asksaveasfilename(defaultextension=".citu")
        if p:
            with open(p, "w") as f: f.write(self.editor.get("1.0", "end"))


if __name__ == "__main__":
    App().mainloop()
