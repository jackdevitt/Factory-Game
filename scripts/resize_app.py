#!/usr/bin/env python3
"""
Sprite Resizer - standalone tool

Pick an image, enter a target size, and it saves a Lanczos-downscaled copy.
Fully standalone - no dependency on any game project folder or structure.

Run with:
    python resize_app.py

Requires: Pillow (pip install pillow)
Tkinter ships with standard Python on Windows/macOS; on Linux you may need
your distro's python3-tk package.
"""

import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from pathlib import Path

from PIL import Image


class ResizerApp:
    def __init__(self, root: tk.Tk):
        self.root = root
        self.root.title("Sprite Resizer")
        self.root.resizable(False, False)

        self.source_path: Path | None = None

        padding = {"padx": 10, "pady": 6}

        # --- Source file picker ---
        frame_file = ttk.Frame(root)
        frame_file.grid(row=0, column=0, sticky="ew", **padding)

        self.file_label = ttk.Label(frame_file, text="No file selected", width=48, anchor="w")
        self.file_label.grid(row=0, column=0, sticky="w")

        ttk.Button(frame_file, text="Choose Image...", command=self.choose_file).grid(row=0, column=1, padx=(10, 0))

        # --- Size inputs ---
        frame_size = ttk.Frame(root)
        frame_size.grid(row=1, column=0, sticky="ew", **padding)

        ttk.Label(frame_size, text="Width:").grid(row=0, column=0, sticky="e")
        self.width_var = tk.StringVar(value="256")
        ttk.Entry(frame_size, textvariable=self.width_var, width=8).grid(row=0, column=1, padx=(4, 16))

        ttk.Label(frame_size, text="Height:").grid(row=0, column=2, sticky="e")
        self.height_var = tk.StringVar(value="256")
        ttk.Entry(frame_size, textvariable=self.height_var, width=8).grid(row=0, column=3, padx=(4, 0))

        self.lock_aspect = tk.BooleanVar(value=True)
        ttk.Checkbutton(
            frame_size, text="Lock aspect ratio", variable=self.lock_aspect
        ).grid(row=1, column=0, columnspan=4, sticky="w", pady=(6, 0))

        # --- Generate button ---
        ttk.Button(root, text="Generate Resized Image", command=self.generate).grid(
            row=2, column=0, sticky="ew", **padding
        )

        # --- Status ---
        self.status_var = tk.StringVar(value="")
        ttk.Label(root, textvariable=self.status_var, foreground="#2a7a2a", wraplength=380).grid(
            row=3, column=0, sticky="w", padx=10, pady=(0, 10)
        )

    def choose_file(self):
        path_str = filedialog.askopenfilename(
            title="Choose an image",
            filetypes=[
                ("Image files", "*.png *.jpg *.jpeg *.webp *.bmp *.tga"),
                ("All files", "*.*"),
            ],
        )
        if not path_str:
            return

        self.source_path = Path(path_str)
        self.file_label.config(text=self.source_path.name)

        # Pre-fill width/height with the source's own dimensions as a
        # starting point, since the user will usually shrink from here.
        try:
            with Image.open(self.source_path) as img:
                self.width_var.set(str(img.width))
                self.height_var.set(str(img.height))
        except Exception:
            pass

        self.status_var.set("")

    def generate(self):
        if not self.source_path or not self.source_path.is_file():
            messagebox.showerror("No file selected", "Choose an image first.")
            return

        try:
            width = int(self.width_var.get())
            height = int(self.height_var.get())
            if width <= 0 or height <= 0:
                raise ValueError
        except ValueError:
            messagebox.showerror("Invalid size", "Width and height must be positive whole numbers.")
            return

        default_name = f"{self.source_path.stem}_{width}x{height}{self.source_path.suffix}"
        save_path_str = filedialog.asksaveasfilename(
            title="Save resized image as",
            initialdir=str(self.source_path.parent),
            initialfile=default_name,
            defaultextension=self.source_path.suffix,
            filetypes=[("Image files", f"*{self.source_path.suffix}"), ("All files", "*.*")],
        )
        if not save_path_str:
            return

        try:
            with Image.open(self.source_path) as img:
                if img.mode != "RGBA":
                    img = img.convert("RGBA")
                resized = img.resize((width, height), Image.LANCZOS)
                resized.save(save_path_str)
        except Exception as e:
            messagebox.showerror("Failed to save", str(e))
            return

        self.status_var.set(f"Saved: {save_path_str}")

    def on_width_change(self, *_):
        if not self.lock_aspect.get() or not self.source_path:
            return
        # Aspect-lock handled via trace callbacks set up below.


def make_aspect_lock(app: ResizerApp):
    """Keeps width/height proportional to the original image when the
    'Lock aspect ratio' checkbox is on, without fighting the user while
    they're mid-edit of the other field."""
    updating = {"flag": False}

    def get_ratio() -> float | None:
        if not app.source_path:
            return None
        try:
            with Image.open(app.source_path) as img:
                return img.width / img.height
        except Exception:
            return None

    def on_width(*_):
        if updating["flag"] or not app.lock_aspect.get():
            return
        ratio = get_ratio()
        if not ratio:
            return
        try:
            w = int(app.width_var.get())
        except ValueError:
            return
        updating["flag"] = True
        app.height_var.set(str(max(1, round(w / ratio))))
        updating["flag"] = False

    def on_height(*_):
        if updating["flag"] or not app.lock_aspect.get():
            return
        ratio = get_ratio()
        if not ratio:
            return
        try:
            h = int(app.height_var.get())
        except ValueError:
            return
        updating["flag"] = True
        app.width_var.set(str(max(1, round(h * ratio))))
        updating["flag"] = False

    app.width_var.trace_add("write", on_width)
    app.height_var.trace_add("write", on_height)


def main():
    root = tk.Tk()
    app = ResizerApp(root)
    make_aspect_lock(app)
    root.mainloop()


if __name__ == "__main__":
    main()
