# Detailed Software Design

## 6. Software Architecture
* **User interface layer('src/main.c')** Handles meanu, reads input, displays result.
* **Application or business-logic layer('src/compliance.c')** Pure, stateless per call thermal compliance engine that evaluates input and computes output. 
* **Validation layer('src/validation.c')** Enforces string formats, numeric ranges, and physical sensor limits before data enters the system.
* **Data-management layer('src/batch.c')** Manages insertion, duplicate prevention, search, and status filtering.
* **File-Storage Layer (`src/file_handler.c`):** Loads/saves persistent batch records (`data/batches.csv`) and imports raw 15 min logger files.
* **Report-Generation Layer (`src/report.c`):** Aggregates fleet wide statistics and exports `data/audit_report.txt`.

## 7. Module Design

| Module | Source / Header | Purpose | Dependencies | Status Codes Returned |
| :--- | :--- | :--- | :--- | :--- |
| **Types** | `include/types.h` | Shared structs, enums, and named constants | None | N/A |
| **Validation** | `src/validation.c`<br>`include/validation.h` | Validate IDs, dose counts, and sensor temperatures | `types.h` | `ERR_OK`, `ERR_NULL_PTR`, `ERR_INVALID_INPUT` |
| **Compliance** | `src/compliance.c`<br>`include/compliance.h` | Analyze temp arrays and assign viability verdict | `types.h`, `validation.h` | `ERR_OK`, `ERR_NULL_PTR`, `ERR_INVALID_INPUT` |
| **Batch** | `src/batch.c`<br>`include/batch.h` | Manage `BatchStore` (add, search, filter, attach readings) | `types.h`, `validation.h`, `compliance.h` | `ERR_OK`, `ERR_NULL_PTR`, `ERR_INVALID_INPUT`, `ERR_DUPLICATE_ID`, `ERR_NOT_FOUND`, `ERR_STORAGE_FULL` |
| **File Handler** | `src/file_handler.c`<br>`include/file_handler.h` | CSV persistence and raw temperature log import | `types.h`, `batch.h`, `validation.h` | `ERR_OK`, `ERR_NULL_PTR`, `ERR_FILE_IO`, `ERR_INVALID_INPUT` |
| **Report** | `src/report.c`<br>`include/report.h` | Compute summary metrics and write `audit_report.txt` | `types.h` | `ERR_OK`, `ERR_NULL_PTR`, `ERR_EMPTY_STORE`, `ERR_FILE_IO` |
| **Main** | `src/main.c` | Application startup, menu loop, workflow routing, exit save | All headers | `0` (success) / non-zero |

## 8. Data Design & Data Dictionary

### Constants
* `MAX_ID_LEN = 20`, `MAX_NAME_LEN = 40`, `MAX_READINGS = 96`, `MAX_BATCHES = 100`
* `SAMPLE_INTERVAL_MIN = 15`
* `SENSOR_MIN_C = -40.0`, `SENSOR_MAX_C = 60.0`
* `FREEZE_LIMIT_C = 0.0`, `SAFE_MIN_C = 2.0`, `SAFE_MAX_C = 8.0`
* `QUARANTINE_CONT_MIN = 30`, `DISCARD_CONT_MIN = 120`
* `QUARANTINE_CUM_MIN = 45`, `DISCARD_CUM_MIN = 180`

### Enumerations
* `ViabilityStatus`: `STATUS_UNAUDITED`, `STATUS_SAFE`, `STATUS_QUARANTINE`, `STATUS_DISCARD`
* `ErrorCode`: `ERR_OK`, `ERR_NULL_PTR`, `ERR_INVALID_INPUT`, `ERR_DUPLICATE_ID`, `ERR_NOT_FOUND`, `ERR_STORAGE_FULL`, `ERR_EMPTY_STORE`, `ERR_FILE_IO`

### Data Dictionary

| Data Item | C Data Type | Valid Range / Size | Description | Validation Rule |
| :--- | :--- | :--- | :--- | :--- |
| `batch_id` | `char[20]` | 3–19 chars | Unique vaccine batch identifier | Non-empty, alphanumeric + `-` only, no spaces/commas |
| `unit_id` | `char[20]` | 3–19 chars | Storage refrigerator ID | Non-empty, alphanumeric + `-` only, no spaces/commas |
| `vaccine_name` | `char[40]` | 2–39 chars | Vaccine product name | Non-empty, no commas |
| `dose_count` | `int` | `1` to `100000` | Number of doses in batch | Must be strictly positive (`> 0`) |
| `readings[]` | `double[96]` | `-40.0` to `60.0` C | Sequential 15-min temperature logs | Every value within `[SENSOR_MIN_C, SENSOR_MAX_C]` |
| `reading_count` | `int` | `0` to `96` | Number of logged samples | Must not exceed `MAX_READINGS` |
| `audit` | `AuditResult` | Struct | Computed min/max, excursion mins, freeze flag, verdict | Populated only by `evaluate_compliance()` |
| `batches[]` | `VaccineBatch[100]` | 0 to 100 items | In-memory batch collection inside `BatchStore` | Bounded by `MAX_BATCHES`; unique `batch_id` |

## 9. Function Design

### Validation Module (`validation.h`)
* **`ErrorCode validate_id(const char *id)`**
  * *Purpose:* Verify Batch ID or Unit ID format.
  * *Preconditions:* `id` is a null terminated string.
  * *Postconditions:* Returns `ERR_OK` if length is 3–19 and contains only letters, digits, or `-`; otherwise `ERR_NULL_PTR` or `ERR_INVALID_INPUT`.
* **`ErrorCode validate_dose_count(int doses)`**
  * *Purpose:* Verify dose count is within `[1, 100000]`.
  * *Returns:* `ERR_OK` or `ERR_INVALID_INPUT`.
* **`ErrorCode validate_temperature(double temp_c)`**
  * *Purpose:* Reject physically impossible sensor faults outside `[-40.0, 60.0]`.
  * *Returns:* `ERR_OK` or `ERR_INVALID_INPUT`.

### Compliance Module (`compliance.h`)
* **`ErrorCode evaluate_compliance(const double *readings, int count, AuditResult *out_result)`**
  * *Purpose:* Scan temperature array, track freeze events, chill readings (`0.1`–`1.9 C`), max consecutive heat streak (`> 8.0 C`), and cumulative heat minutes; assign `ViabilityStatus`.
  * *Inputs:* `readings` (pointer to array), `count` (`1` to `MAX_READINGS`).
  * *Output:* Populates `*out_result`.
  * *Errors Handled:* `ERR_NULL_PTR` (if `readings` or `out_result` is `NULL`), `ERR_INVALID_INPUT` (if `count <= 0`, `count > MAX_READINGS`, or any reading fails `validate_temperature()`).

### Batch Module (`batch.h`)
* **`void init_batch_store(BatchStore *store)`** — Zeroes count and initializes store safely.
* **`ErrorCode add_batch(BatchStore *store, const VaccineBatch *batch)`** — Validates fields, checks capacity (`ERR_STORAGE_FULL`), rejects duplicate `batch_id` (`ERR_DUPLICATE_ID`), inserts record.
* **`int find_batch_by_id(const BatchStore *store, const char *batch_id)`** — Returns array index (`>= 0`) or `-1` if not found / invalid input.
* **`ErrorCode set_batch_readings(BatchStore *store, const char *batch_id, const double *readings, int count)`** — Attaches validated readings and runs `evaluate_compliance()` automatically.
* **`int filter_batches_by_status(const BatchStore *store, ViabilityStatus status, int *out_indices, int max_out)`** — Writes matching indices into `out_indices` and returns match count.

### File Handler Module (`file_handler.h`)
* **`ErrorCode save_batches_csv(const char *filepath, const BatchStore *store)`** — Writes all batches and readings to CSV.
* **`ErrorCode load_batches_csv(const char *filepath, BatchStore *store)`** — Reads CSV line-by-line via `fgets()`, validates every field, and populates `store`.
* **`ErrorCode import_temperature_log(const char *filepath, double *out_readings, int max_readings, int *out_count)`** — Reads numeric temperature values from a logger text file.

### Report Module (`report.h`)
* **`ErrorCode compute_fleet_summary(const BatchStore *store, FleetSummary *out_summary)`** — Totals batches and doses across `SAFE`, `QUARANTINE`, `DISCARD`, and `UNAUDITED`, plus compliance percentage.
* **`ErrorCode export_audit_report(const char *filepath, const BatchStore *store)`** — Writes formatted human-readable report to `data/audit_report.txt`.

---

## 10. Input-Validation Plan
* **Console Input:** All user input is read with `fgets()` into fixed buffers (never `gets()` or raw `scanf("%s")`) and parsed using `strtol()` / `strtod()` to detect non-numeric garbage and trailing characters.
* **Empty Input & Length:** Strings are trimmed of `\n`; empty strings or strings exceeding buffer bounds are rejected.
* **Identifiers & Duplicates:** IDs must match allowed characters (`A-Z`, `a-z`, `0-9`, `-`) and are checked against `find_batch_by_id()` before insertion.
* **Numeric Bounds:** Dose counts must be `1..100000`; temperatures must be `-40.0..60.0 C`; menu choices outside valid range re-prompt safely.
* **File Data:** Corrupt CSV rows or non-numeric log lines are caught during parsing without crashing or leaving half-written structs in memory.

---

## 11. File-Handling Plan

| File Path | Format | Purpose | Lifecycle | Error Handling |
| :--- | :--- | :--- | :--- | :--- |
| `data/batches.csv` | Text (CSV) | Persistent database of batches and temperature logs | Read on startup; overwritten on Save/Exit | Missing file on first run starts an empty store; write/open failures return `ERR_FILE_IO` |
| `data/sample_log.txt` | Plain text (1 temp/line) | Simulated refrigerator logger export for import | Read on user request | Missing file or corrupt line returns `ERR_FILE_IO` / `ERR_INVALID_INPUT` |
| `data/audit_report.txt` | Formatted text | Human-readable compliance summary report | Created/overwritten on Export Report | Checks `fopen()` and `fprintf()` return values; always calls `fclose()` |

---

## 12. Error-Handling Strategy
* Every non-trivial function returns an `ErrorCode` enum value; callers never ignore return values.
* Pointer arguments are checked for `NULL` at the start of every public function (`ERR_NULL_PTR`).
* Collection bounds are checked before writing (`ERR_STORAGE_FULL`) and before indexing (`ERR_NOT_FOUND`).
* A helper function `error_to_string(ErrorCode err)` converts codes into clear user-facing messages in `main.c`.

## 13. Application Flow

![Application Flowchart](Application_Flow.png)

## 14. Unit-Test Plan (Google Test)

| Test Suite | Function Tested | Case Type | Input Condition | Expected Output |
| :--- | :--- | :--- | :--- | :--- |
| `ValidationTest` | `validate_id` | Positive | `"VAC-2026-01"` | `ERR_OK` |
| `ValidationTest` | `validate_id` | Negative | `""`, `NULL`, `"VAC,01"` | `ERR_INVALID_INPUT` / `ERR_NULL_PTR` |
| `ValidationTest` | `validate_temperature` | Boundary | `-40.0`, `60.0` vs `-40.1`, `60.1` | `ERR_OK` inside, `ERR_INVALID_INPUT` outside |
| `ComplianceTest` | `evaluate_compliance` | Positive (Safe) | `[4.0, 5.2, 6.1, 4.8]` | `ERR_OK`, `STATUS_SAFE` |
| `ComplianceTest` | `evaluate_compliance` | Positive (Door Spike) | `[4.2, 8.5, 5.0]` (15-min spike) | `ERR_OK`, `STATUS_SAFE`, `max_cont=15` |
| `ComplianceTest` | `evaluate_compliance` | Positive (Quarantine) | `[4.2, 8.6, 9.1, 8.4, 5.0]` (45-min) | `ERR_OK`, `STATUS_QUARANTINE`, `max_cont=45` |
| `ComplianceTest` | `evaluate_compliance` | Boundary (Freeze) | `[4.0, 0.0, 4.5]` (exact `0.0 C`) | `ERR_OK`, `STATUS_DISCARD`, `freeze=1` |
| `ComplianceTest` | `evaluate_compliance` | Boundary (End Streak) | `[5.0, 8.5, 8.7]` (streak at array end) | `ERR_OK`, `STATUS_QUARANTINE`, `max_cont=30` |
| `ComplianceTest` | `evaluate_compliance` | Boundary (Long Heat) | 8 consecutive readings at `9.0 C` (120 min) | `ERR_OK`, `STATUS_DISCARD` |
| `ComplianceTest` | `evaluate_compliance` | Negative | `NULL` array or `count = 0` | `ERR_NULL_PTR` / `ERR_INVALID_INPUT` |
| `BatchTest` | `add_batch` | Positive / Negative | Unique ID then duplicate ID | `ERR_OK`, then `ERR_DUPLICATE_ID` |
| `BatchTest` | `find_batch_by_id` | Positive / Negative | Existing ID vs missing ID | Valid index `>= 0` vs `-1` |