# PCB evidence

This directory is reserved for **model-identified PCB evidence**.

At archive creation, no original PCB image files were supplied as repository assets in this branch. Existing web references and teardown URLs are recorded in the research index; they are not silently copied here.

## Required structure

```
BOARDS/
  <manufacturer>_<model>/
    README.md
    original/
      pcb_top.jpg
      pcb_bottom.jpg
      markings/
    annotated/
      pcb_top_annotated.png
      pcb_bottom_annotated.png
    component-list.csv
    revision-notes.md
```

## Acceptance rules
- Both sides preferred; if only one side exists, state that explicitly.
- Record exact model and PCB revision visible in the source.
- Preserve the original image unchanged; annotations are separate files.
- Do not use images from a different model as substitutes.
- Record source URL, author, date retrieved and redistribution permission.
- If permission is unknown, store a link and original observations instead of mirroring the image.
- Never invent component markings from blurry photos.
