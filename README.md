# Cold-Chain Vaccine Storage Temperature Compliance System

**Engineering Domain:** Healthcare & Biomedical Logistics (Cold-Chain Management)

---

## Problem Statement
Standard vaccines must remain between **2.0 °C and 8.0 °C** throughout storage and distribution. During power outages, compressor failures, or door-open events, hospital pharmacists and cold-chain technicians must inspect 15-minute refrigerator temperature logs to decide whether a batch is still viable. Manually reviewing raw logs risks missing instant freeze events ($\le 0.0\text{ }^\circ\text{C}$) or miscounting consecutive heat-excursion durations ($> 8.0\text{ }^\circ\text{C}$), leading to either unsafe clinical use or unnecessary vaccine wastage.

## Proposed Solution
A modular, command-line C engineering application that stores vaccine batch records, validates physical sensor readings, automatically audits 15-minute temperature arrays against deterministic thermal safety rules, persists records to CSV, and generates formatted compliance reports.

---

## Key Features
* **Batch Management:** Register vaccine batches with unique IDs, storage unit IDs, vaccine names, and dose counts.
* **Flexible Temperature Input:** Enter 15-minute readings manually or import directly from refrigerator logger text files (`data/sample_log.txt`).
* **Automated Compliance Engine:** Detects instant freezes ($\le 0.0\text{ }^\circ\text{C}$), chill-zone warnings ($0.1\text{ }^\circ\text{C}$–$1.9\text{ }^\circ\text{C}$), longest continuous heat streak ($> 8.0\text{ }^\circ\text{C}$), and total cumulative heat time to classify batches as **`SAFE`**, **`QUARANTINE`**, or **`DISCARD`**.
* **Search & Filter:** Look up any batch by ID or filter records by `ViabilityStatus`.
* **Persistent Storage & Reporting:** Automatically loads/saves `data/batches.csv` and exports a fleet-wide audit summary to `data/audit_report.txt`.
* **Automated Unit Testing:** 23 Google Test cases covering positive, negative, and boundary-value conditions.

## Functional Requirements Summary
| ID | Requirement |
| :--- | :--- |
| **FR-01 / FR-02** | Add unique vaccine batch records and reject duplicate IDs or invalid inputs. |
| **FR-03 / FR-04** | Attach 15-minute temperature logs (manual or file import) and reject readings outside sensor limits (`-40.0` to `60.0 °C`). |
| **FR-05 / FR-06** | Compute min/max temperatures, excursion durations, and freeze flags to classify each batch as `SAFE`, `QUARANTINE`, or `DISCARD`. |
| **FR-07 / FR-08** | Search batches by Batch ID and filter stored batches by viability status. |
| **FR-09 / FR-10** | Persist records in `data/batches.csv` and export formatted summary reports to `data/audit_report.txt`. |

---

## Software Architecture
The application separates user interaction (`main.c`) from validation, compliance math, storage, file I/O, and reporting so every core module can be tested independently.

![System Architecture](docs/architecture.png)

*(See `docs/project_proposal.md`, `docs/detailed_design.md`, and `docs/flowchart.png` for complete Phase 1 and Phase 2 design documentation.)*

### Module Descriptions
| Module | Files | Responsibility |
| :--- | :--- | :--- |
| **Types** | `include/types.h` | Shared `struct`s, `enum`s (`ViabilityStatus`, `ErrorCode`), and named constants. |
| **Validation** | `src/validation.c`<br>`include/validation.h` | Validates IDs, vaccine names, dose counts, sensor bounds, and maps enums to strings. |
| **Compliance** | `src/compliance.c`<br>`include/compliance.h` | Core thermal analyzer that computes streaks, freeze flags, and final verdicts. |
| **Batch** | `src/batch.c`<br>`include/batch.h` | Manages in-memory `BatchStore` (add, duplicate check, search, status filter, attach logs). |
| **File Handler** | `src/file_handler.c`<br>`include/file_handler.h` | Loads/saves `data/batches.csv` and imports raw logger `.txt` files safely. |
| **Report** | `src/report.c`<br>`include/report.h` | Computes fleet compliance metrics and writes `data/audit_report.txt`. |
| **Main CLI** | `src/main.c` | Startup load, safe `fgets`-based menu loop, workflow routing, and exit save. |

---

## Repository Folder Structure
```text
cold-chain-vaccine-compliance/
├── src/
│   ├── main.c
│   ├── validation.c
│   ├── compliance.c
│   ├── batch.c
│   ├── file_handler.c
│   └── report.c
├── include/
│   ├── types.h
│   ├── validation.h
│   ├── compliance.h
│   ├── batch.h
│   ├── file_handler.h
│   └── report.h
├── tests/
│   ├── test_validation.cpp
│   ├── test_compliance.cpp
│   ├── test_batch.cpp
│   └── test_report.cpp
├── data/
│   ├── batches.csv
│   └── sample_log.txt
├── docs/
│   ├── project_proposal.md
│   ├── detailed_design.md
│   ├── architecture.png
│   └── flowchart.png
├── Makefile
├── .gitignore
├── LICENSE
└── README.md
```

---

## C Concepts & Coding Standards
* **C Concepts Used:** `struct` (`VaccineBatch`, `AuditResult`, `BatchStore`, `FleetSummary`), `enum` (`ViabilityStatus`, `ErrorCode`), `#define` named constants, fixed-size arrays, pointers and `const` correctness, header guards with `extern "C"` linkage, strict `strtol`/`strtod` parsing, and checked `stdio.h` file I/O (`fopen`, `fgets`, `fprintf`, `fclose`).
* **Coding Standards:** 4-space indentation, consistent naming conventions, single-responsibility functions, no global variables, no unsafe `gets()`/`scanf("%s")` calls, and zero warnings under `-std=c11 -Wall -Wextra -Wpedantic`.

---

## Prerequisites
* **OS:** Linux / Ubuntu (or Windows with WSL Ubuntu)
* **Tools:** `gcc`, `g++`, `make`, and Google Test (`libgtest-dev`)

Install dependencies on Ubuntu if needed:
```bash
sudo apt update
sudo apt install -y build-essential libgtest-dev
```

---

## Build, Run & Test Instructions
Clone the repository and run the automated `Makefile` targets from the project root:

```bash
git clone [https://github.com/](https://github.com/)[your-username]/cold-chain-vaccine-compliance.git
cd cold-chain-vaccine-compliance
```

* **Build the application (warning-free):**
  ```bash
  make all
  ```
* **Run the application:**
  ```bash
  make run
  ```
* **Build and execute all Google Test unit tests:**
  ```bash
  make test
  ```
* **Clean generated object files and executables:**
  ```bash
  make clean
  ```

---

## Sample Input & Output

### Sample Input (`data/sample_log.txt`)
```text
# Medical Refrigerator FRIDGE-04 - 15-minute temperature log (deg C)
4.5
4.8
5.2
8.4
8.9
8.5
5.6
4.9
```

### Sample Interactive Session (`make run`)
```text
Loaded 3 batch record(s) from 'data/batches.csv'.

==================================================
  COLD-CHAIN VACCINE TEMPERATURE COMPLIANCE TOOL
==================================================
  1. Add New Vaccine Batch
  2. Import / Enter Temperature Readings & Audit
  3. Search / Filter Batches
  4. Export Compliance Audit Report
  5. Save & Exit
==================================================
Enter choice (1 - 5): 1

--- Add New Vaccine Batch ---
Enter Batch ID (e.g. VAC-2026-04): VAC-2026-04
Enter Storage Unit ID (e.g. FRIDGE-04): FRIDGE-04
Enter Vaccine Name (e.g. Covishield): Polio
Enter Dose Count (1 - 100000): 400
Success: Batch 'VAC-2026-04' added (Status: UNAUDITED).

Enter choice (1 - 5): 2
Enter Batch ID to audit: VAC-2026-04
Choose input method (1 or 2): 1
Enter log file path: data/sample_log.txt

Compliance audit complete (8 readings processed):
--------------------------------------------------
Batch ID       : VAC-2026-04
Storage Unit   : FRIDGE-04
Vaccine Name   : Polio
Dose Count     : 400
Readings Logged: 8 (interval: 15 min)
Min / Max Temp : 4.5 C / 8.9 C
Max Heat Streak: 45 min
Total Heat Time: 45 min
Freeze Detected: No
Chill Detected : No
Status Verdict : QUARANTINE
--------------------------------------------------
```

---

## Unit-Testing Summary
Running `make test` compiles and executes **23 automated Google Test cases** across four test suites:
* **`ValidationTest` (5 tests):** Valid/invalid/NULL IDs, vaccine name comma checks, dose count limits, and `-40.0 °C` to `60.0 °C` sensor boundaries.
* **`ComplianceTest` (9 tests):** Safe ranges, exact `2.0 °C`/`8.0 °C` boundaries, 15-min door-open spikes, 45-min `QUARANTINE` streaks, end-of-array active streaks, instant `0.0 °C` freeze `DISCARD`, chill-zone alerts, 120-min prolonged heat `DISCARD`, and NULL/corrupt inputs.
* **`BatchTest` (6 tests):** Add/find records, duplicate ID rejection, auto-auditing on reading attach, error isolation, status filtering, and `MAX_BATCHES` capacity limits.
* **`ReportTest` & `FileHandlerTest` (3 tests):** Fleet dose/compliance-rate aggregation, empty-store error checks, and CSV save/load round-trip persistence with automatic temp-file cleanup.

## Error-Handling Summary
All module functions return standardized `ErrorCode` values (`ERR_OK`, `ERR_NULL_PTR`, `ERR_INVALID_INPUT`, `ERR_DUPLICATE_ID`, `ERR_NOT_FOUND`, `ERR_STORAGE_FULL`, `ERR_EMPTY_STORE`, `ERR_FILE_IO`). Every pointer argument, numeric range, buffer length, and file operation is checked before modifying state, ensuring invalid inputs print clear messages and return safely to the menu without crashing.

---

## Known Limitations
* Assumes a fixed 15-minute logging interval (`SAMPLE_INTERVAL_MIN = 15`) rather than variable timestamps.
* Uses static capacity limits (`MAX_BATCHES = 100`, `MAX_READINGS = 96` per batch / 24-hour window).
* Applies one standard 2 °C–8 °C vaccine compliance profile rather than vaccine-specific thermal profiles (e.g., ultra-cold mRNA freezers).

## Future Enhancements
* Support variable ISO-8601 timestamps and detect missing/dropped sensor intervals.
* Add vaccine-type lookup tables (e.g., standard 2–8 °C vs. -20 °C frozen vaccines).
* Switch `BatchStore` to dynamic memory allocation (`realloc`) for unlimited batch history.
* Add batch deletion and CSV export filtered by storage unit ID.

---

## Student Information
* **Name:** Aditya Kanthale
* **Roll Number:** 67
* **Division / Batch:** A
* **GitHub Repository:** https://github.com/adityakanthale17-blip/cold-chain-vaccine-compliance
