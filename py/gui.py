import build_webp_bundle
import subprocess
from pathlib import Path
import tkinter
from tkinter import filedialog, ttk, messagebox

class ioMenu(tkinter.Tk):
    def __init__(self):
        super().__init__()
        self.title("Webp Bundler")
        thiscwd = Path.cwd()
        self.in_dir = tkinter.StringVar(value=str(thiscwd))
        self.out_file = tkinter.StringVar(value=str(thiscwd / "assets"))
        self.ttk_row(label="Input Folder:", var=self.in_dir, command=self.dir_search, row=0)
        self.ttk_row(label="Output File:", var=self.out_file, command=self.dir_set, row=1)
        bundle = ttk.Button(self, text="Bundle", command=self.make_bundle)
        bundle.grid(row=2, column=0, columnspan=3, pady=(10, 8), sticky="EW")
        self.columnconfigure(1, weight=1)
    
    def ttk_row(self, label, var, command, row):
        ttk.Label(self, text=label).grid(row=row, column=0, padx=(8, 4), pady=4, sticky="W")
        ttk.Entry(self, textvariable=var, width=40).grid(row=row, column=1, padx=4, pady=4, sticky="EW")
        ttk.Button(self, text="Select", command=command).grid(row=row, column=2, padx=(4, 8), pady=4)
    
    def dir_search(self):
        initial = self.in_dir.get() or None
        path = filedialog.askdirectory(title="Select input folder", initialdir=initial)
        if path:
            self.in_dir.set(Path(path))
            self.out_file.set(Path(path + "/assets"))
    
    def dir_set(self):
        initial = self.in_dir.get() or None
        path = filedialog.asksaveasfilename(title="Select output file", initialfile="assets", initialdir=initial, filetypes=[("All files", "*.*"),])
        if path:
            self.out_file.set(Path(path))
    
    def make_bundle(self):
        src = Path(self.in_dir.get())
        dest = Path(self.out_file.get())
        try:
            webplist = build_webp_bundle.get_list(src)
            build_webp_bundle.build_assets(webplist, dest)
            messagebox.showinfo("Webp Bundler", f"Successfully wrote {len(webplist)} items.")
        except Exception as e:
            messagebox.showerror("Webp Bundler", str(e))

if __name__ == "__main__":
    ioMenu().mainloop()