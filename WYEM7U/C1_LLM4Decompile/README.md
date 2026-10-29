# C1 – Binary decompilation with LLM4Decompile (WYEM7U)

Replicates LLM4Decompile (Tan et al., 2024) with `LLM4Binary/llm4decompile-1.3b-v1.5` on an original
dataset of 100 C programs, scored with the paper's re-executability metric. Full write-up:
`report/C1_report.pdf`.

## Result
1200 tasks (100 programs × 3 functions × O0–O3). 97 prompts were longer than the 2048-token limit;
the model answered the other 1103. After decoding (cell 7b), 6 answers are re-executable:

| Level | Re-executability | Paper (HumanEval-Decompile) |
|-------|------------------|-----------------------------|
| O0    | 0.73% (2/273)    | 47.20% |
| O1    | 0.68% (2/293)    | 20.61% |
| O2    | 0.35% (1/286)    | 21.22% |
| O3    | 0.40% (1/251)    | 20.24% |
| Avg   | 0.54% (6/1103)   | 27.32% |

Outcomes: 726 compile_error, 305 no_function_in_output, 54 wrong_output, 12 timeout, 6 re_executable,
97 prompt_too_long. Paper values: arXiv:2403.05286v3, Table 1, LLM4Decompile-End-1.3B.

## Files
- `code/C1_pipeline.ipynb` – the executed Colab pipeline (compile → disassemble → decompile → decode/re-score → metrics)
- `code/validate_dataset.py` – checks the 100 programs (compile O0–O3, ≥250 lines, ≥5 functions, NEPTUN code, identical output across levels, similarity < 0.5)
- `code/scan_printf.py` – finds unsequenced side effects inside printf argument lists
- `dataset/src/prog_001.c … prog_100.c` – the dataset
- `dataset/C1_dataset_all100.zip` – the same 100 programs, the file the notebook loads from Drive
- `results/` – `summary_by_opt.csv`, `status_by_opt.csv`, `charts/`, `identity_selftest.txt` (harness self-test, 1200/1200), `validation_full.txt` (validator output for all 100 programs), an example model input
- `screenshots/` – evidence for every stage (Fig. 1–12 in the report)
- `report/` – `C1_report.pdf` (and the .docx source)

## Run (Google Colab)
1. Upload `dataset/C1_dataset_all100.zip` and `code/validate_dataset.py` to Google Drive folder `MyDrive/CyberLab2_C1/`.
2. Open `code/C1_pipeline.ipynb` in Colab, select Runtime → Change runtime type → T4 GPU.
3. Quick test: set `PROGRAM_LIMIT = 5` in cell 1, then Runtime → Run all.
4. Full run: set `PROGRAM_LIMIT = None`, Run all (about three hours on a T4). Progress is checkpointed to Drive;
   after a disconnect just Run all again and it resumes. Cell 7b then decodes the saved answers and re-scores them.
5. Results: `MyDrive/CyberLab2_C1/results_model/` (metrics.csv, summary_by_opt.csv, status_by_opt.csv, charts/).

Pipeline self-test without GPU: `DECOMPILER = "identity"` (gives 100 % re-executability, see `results/identity_selftest.txt`).
