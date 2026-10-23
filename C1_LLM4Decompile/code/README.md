# C1 – Binary decompilation with LLM4Decompile (WYEM7U)

## Files
- `C1_pipeline.ipynb` – the full pipeline (compile → disassemble → decompile → re-executability → metrics)
- `validate_dataset.py` – checks the 100 programs (compile O0–O3, ≥250 lines, ≥5 functions, NEPTUN code, identical output across levels, similarity < 0.5)
- `scan_printf.py` – finds unsequenced side effects inside printf argument lists
- `../dataset/src/prog_001.c … prog_100.c` – the dataset

## Run (Google Colab)
1. Upload `C1_dataset_all100.zip` and `validate_dataset.py` to Google Drive folder `MyDrive/CyberLab2_C1/`.
2. Open `C1_pipeline.ipynb` in Colab, select Runtime → Change runtime type → T4 GPU.
3. Quick test: set `PROGRAM_LIMIT = 5` in cell 1, then Runtime → Run all.
4. Full run: set `PROGRAM_LIMIT = None`, Run all. Progress is checkpointed to Drive;
   after a disconnect just Run all again and it resumes.
5. Results: `MyDrive/CyberLab2_C1/results_model/` (metrics.csv, summary_by_opt.csv, status_by_opt.csv, charts/).

Pipeline self-test without GPU: `DECOMPILER = "identity"` (must give 100 % re-executability).
