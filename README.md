
# PinjamLab Module 5 — Database, Unit Testing & Version Control

Part of Laboratorium Pemrograman II (`25MP7716G014`), S1 Informatika, Universitas Muhammadiyah Surabaya.

## 1. Project Overview

PinjamLab is a C++20 and Python application for managing equipment loans. Module 5 focuses on database access, SQL constraints, parameterized queries, unit testing, SQL injection prevention, and reproducible execution.

## 2. Environment

Verified environment:
- Operating system: Windows 11
- Compiler: GCC 13.2.0
- Python: 3.14.0
- pytest: 9.1.1
- Database: SQLite 3.50.4

## 3. Project Structure

- `cpp/` — C++20 domain, DAO, service, application, and tests.
- `py/` — Python domain, DAO, service, application, and tests.
- `sample-data/` — Database schema, seed data, and injection evidence.
- `tools/` — Minimal test runner and C++ demonstration tool.
- `third_party/sqlite3/` — SQLite amalgamation.
- `docs/PREDICTION.md` — Lab 1.5 predictions and evidence-integrity note.
- `run_tests.sh` — Builds and executes the test suites.
- `run_app.sh` — Runs the C++ or Python application.

## 4. Database Design

The database contains three main tables:

- `members`: member ID, name, and maximum loan limit.
- `equipment`: equipment tag, model, daily fine, and equipment state.
- `loans`: loan ID, equipment tag, member ID, and loan duration.

Primary keys identify records. Foreign keys connect loans to members and equipment. CHECK constraints enforce positive loan duration, positive member limits, non-negative fines, and valid equipment states.

An index on `loans(member_id)` supports member-loan queries.

## 5. DAO Implementation

Both C++ and Python implementations provide:
- Save a loan using parameterized SQL.
- Find loans by member ID using bound parameters.
- A deliberately vulnerable method used only for injection demonstrations.

The save operation uses a transaction. The C++ implementation uses SQLite statements and RAII wrappers. The Python implementation uses SQLite parameter binding and a database transaction context.

## 6. SQL Injection Demonstration

The project contains a deliberately vulnerable query for testing and educational demonstration.

The captured evidence is stored in:

`sample-data/exploit-inputs.txt`

Observed results:
- Vulnerable query: normal search returned 2 rows; crafted input returned 30 rows.
- Fixed parameterized query: normal search returned 2 rows; crafted input returned 0 rows.

The corrected implementation binds the member ID as data instead of concatenating it into SQL text.

The injection tests verify that the fixed method remains resistant and that the database table remains available.

## 7. Test Results

Verified by running `bash run_tests.sh` on 2026-12-22:

| Test suite | Result |
|---|---:|
| Domain purity check | PASS |
| C++ DAO | 12 passed |
| C++ injection | 4 passed |
| C++ service rules | 5 passed |
| Python pytest | 24 passed |
| Database rebuild | PASS |
| Overall test script | SUCCESS |

The C++ suite contains 21 passing tests. The Python suite contains 24 passing tests.

### Minimal runner comparison

`tools/minirunner.py` runs test functions without supplying pytest fixtures.

The compatibility test file contains three tests that can run without fixtures. The other Python test files use the `db` fixture from `conftest.py`, which the minimal runner does not implement.

Therefore, the minimal runner reports 3 passed on the compatibility file, while pytest runs the full suite and reports 24 passed. These are different test scopes and should not be interpreted as equivalent full-suite results.

## 8. Application Verification

The following commands were executed successfully:

### C++ application

```bash
bash run_app.sh
```

The application rebuilt the database and displayed all 12 members with their active-loan counts and limits.

### Python application

```bash
bash run_app.sh py LP-001 M-103 5
```

Observed output:

```text
OK: L-1 -- LP-001 to M-103 for 5 day(s)
```

## 9. Evidence and Reproducibility

To execute the test suite:

```bash
bash run_tests.sh
```

To run the C++ application:

```bash
bash run_app.sh
```

To run the Python application:

```bash
bash run_app.sh py LP-001 M-103 5
```

The SQL injection capture is available in `sample-data/exploit-inputs.txt`.

Lab 1.5 predictions are documented in `docs/PREDICTION.md`. The document includes an evidence-integrity note explaining that it was prepared after an initial test run. Its commit history is retained without rewriting timestamps.

## 10. Version Control

Repository:

https://github.com/sotymostafa03-star/pinjamlab

The project is currently pushed to the `main` branch. The recorded initial commit is:

`77955cf docs: add Module 5 lab predictions`

The working tree was verified clean and synchronized with `origin/main`.

Partner pull-request reviews, merge-conflict evidence, and live demonstration evidence must be completed separately as required by the assignment.
