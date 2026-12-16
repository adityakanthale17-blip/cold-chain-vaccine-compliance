## 5.1 Project Title
**Cold-Chain Vaccine Storage Temperature Compliance System**

## 5.2 Student Information
* **Student name:** Aditya Surendra Kanthale
* **Roll number:** A67
* **Division or batch:** A
* **Project title:** Cold-Chain Vaccine Storage Temperature Compliance System
* **GitHub repository link:** https://github.com/adityakanthale17-blip/cold-chain-vaccine-compliance

## 5.3 Engineering Scenario

* **The selected domain:** Healthcare & Biomedical Logistics
* **The real-world situation:** Standard Vaccines must be stored between **2.0C and 8.0C** to maintain potency. Sensors inside medical refrigerators record temperatures at fixed 15 min intervals.
* **Where the problem occurs:** Hospital pharmacies, vaccine depots, and primary healthcare cold-storage unnits during power outages, compressor faults, or accidental door opens.
* **Who faces the problem:** Cold chain tecnicians, hospital pharmacies, and quality assurance officers.
* **Why a software solution is useful:** Manually inspecting dozens of temprature readings per batch is slow and error prone. A software tool instantly detect freeze events, calculates continuous and cumulative heat durations, and enforces safety rules across every batch.

## 5.4 Problem Statement

* **The existing problem** When temprature excursion occurs, staff must determine whether affected batch remian safe, require quarantine for review, or must be discarded.
* **Limitations of the current approach** Manual log review risks human miscalculation, leading to either administering degraded vaccines or discarding viable stock.
* **Information that needs to be managed** Batch identifiers, storage unit IDs, dose counts, 15 min temprature readings, sensor validity bounds, excursion durations, and final statuses.
* **Expected result from the proposed solution** A modular C command-line application that validates batch and temperature data, automates compliance auditing (`SAFE`, `QUARANTINE`, `DISCARD`), persists records to disk, and generates summary compliance reports.

## 5.5 Proposed Solution

* **What the application will do** Register vaccine batches, ingets 15- min temprature logs (manually?text files), run compliance analysis, and store records.
* **How it will help the user** Eliminates manual calculation errors, flags corrupted sensor readings before analysis and gives instant visibility into at risk batches and viable doses.
* **What major operations it will support**
    * Add, search, and filter vaccine batch records
    * Validate IDs, dose counts, and physical sensor ranges(-40.0C to 60.0C)
    * Import temprature logs from text files
    * Compute min/max temprature, max continuous heat excursion, total cumulative heat excursion, and freeze detection.
    * Classify batch viability (`SAFE`, `QUARANTINE`, `DISCARD`)
    * Persist batch data to CSV and export formatted audit reports
* **What output or reports it will generate** Per-batch compliance breakdown on screen and a consolidated text report (`data/audit_report.txt`) detailing total batches audited, viable vs. lost doses, and overall compliance rate.

## 5.6 Target Users
* **Cold Chain Technician:** Registers new vaccine batches, imports refrigerator temperature logs, and runs compliance checks after storage incidents.
* **Hospital Pharmacist:** Searches specific batch IDs, filters `QUARANTINE` or `DISCARD` batches, and reviews exported audit reports to authorize or block clinical release.

## 5.7 Project Scope

### In-scope features
* Command-line menu interface for managing up to 100 vaccine batches.
* Fixed 15-minute sampling interval (`SAMPLE_INTERVAL_MIN = 15`), up to 96 readings per batch (24-hour monitoring window).
* Deterministic compliance rules: instant freeze detection (0.0C), continuous heat-streak tracking (>8.0C), cumulative heat tracking, and chill-zone alerts (0.1C to 1.9C).
* Strict input validation and standardized error-code handling.
* Persistent CSV storage (`data/batches.csv`), raw temperature log import, and text report generation (`data/audit_report.txt`).
* Automated unit testing with Google Test (`make test`) and Makefile build automation.
### Out-of-scope features
* Direct hardware interfacing with live IoT temperature sensors or serial ports.
* Graphical User Interface (GUI), web dashboard, or mobile notifications.
* Multi-user authentication, role-based access control, or cloud database integration.

## 5.8 Functional Requirements
* **FR-01:** The system shall allow the user to add a new vaccine batch record with a unique Batch ID, Storage Unit ID, and positive dose count.
* **FR-02:** The system shall reject duplicate Batch IDs and invalid or empty text fields.
* **FR-03:** The system shall allow attaching 15-minute temperature readings to a batch via manual entry or text-file import.
* **FR-04:** The system shall validate every temperature reading against physical sensor limits (-40.0C to 60.0C) and reject out-of-range values.
* **FR-05:** The system shall analyze a batch's temperature sequence to compute minimum temperature, maximum temperature, freeze detection, maximum continuous heat excursion (min), and total cumulative heat excursion (min).
* **FR-06:** The system shall classify each audited batch as `SAFE`, `QUARANTINE`, or `DISCARD` based on predefined thermal thresholds.
* **FR-07:** The system shall allow searching for a specific vaccine batch using its Batch ID.
* **FR-08:** The system shall allow filtering and listing batches by their  Viability Status.
* **FR-09:** The system shall persist all batch records to `data/batches.csv` and reload them automatically on application startup.
* **FR-10:** The system shall generate a formatted compliance summary report (`data/audit_report.txt`) containing total doses safe, quarantined, and discarded.

## 5.9 Non-Functional Requirements
* **Code readability**
* **Modular design**
* **Input validation**
* **Error handling**
* **Warning-free compilation**
* **Automated unit testing**
* **Build automation**
* **Documentation**
* **Version control**

## 5.10 Initial Modules
* **`main` (`src/main.c`):** Application entry point, startup data load, menu loop, and exit save.
* **`validation` (`src/validation.c`, `include/validation.h`):** Validates Batch IDs, Unit IDs, dose counts, and temperature sensor bounds.
* **`compliance` (`src/compliance.c`, `include/compliance.h`):** Core temperature array analyzer, tracks freeze events, consecutive/total heat excursions, and assigns viability status.
* **`batch` (`src/batch.c`, `include/batch.h`):** Manages the in memory batch collection (insertion, duplicate checks, search by ID, status filtering).
* **`file_handler` (`src/file_handler.c`, `include/file_handler.h`):** Handles loading/saving `data/batches.csv` and importing raw temperature log files.
* **`report` (`src/report.c`, `include/report.h`):** Aggregates fleet-wide statistics (safe vs. lost doses, compliance rate) and writes `data/audit_report.txt`.

## 5.11 Initial Architecture Diagram

![System Architecture](architecture.png)

## 5.12 High-Level Workflow
1. **Start & Initialize:** Application launches, initializes the batch collection, and loads saved records from `data/batches.csv`.
2. **Main Menu:** Displays options (Add Batch, Import/Enter Readings, Run Compliance Audit, Search/Filter Batches, Export Audit Report, Save & Exit).
3. **Input & Validation:** Receives user selection and data; validates all inputs and displays clear error messages on invalid entries without crashing.
4. **Processing:** Routes valid requests to `batch.c`, `compliance.c`, `file_handler.c`, or `report.c` and displays results.
5. **Save & Exit:** Writes updated records back to `data/batches.csv` and exits cleanly.

## 5.13 Planned C Concepts
* **Structures (`struct`):** Group related batch attributes (`VaccineBatch`) and audit metrics (`AuditResult`) into cohesive data models.
* **Enumerations (`enum`):** Represent finite states (`ViabilityStatus`) and standardized function return codes (`ErrorCode`) cleanly without magic numbers.
* **Constants (`#define`):** Define temperature limits (`MIN_SAFE_C`, `MAX_SAFE_C`, `FREEZE_LIMIT_C`), array bounds, and sampling intervals in one place.
* **Arrays & Strings:** Store fixed-size batch collections, temperature reading sequences, and character buffers (`batch_id`, `unit_id`) safely using bounded string functions.
* **Pointers:** Pass structures and arrays efficiently by reference, and return computed results through output pointer parameters.
* **Functions & Header Guards:** Isolate single-responsibility operations across modules with `extern "C"` linkage for Google Test compatibility.
* **File Handling (`fopen`, `fgets`, `sscanf`, `fprintf`, `fclose`):** Persist batch records, import logger files, and generate text audit reports with full error checking.
