# Module 5 — Lab 1 Predictions

## 1.5 Predictions Before Final Verification

**Project:** PinjamLab  
**Repository:** sotymostafa03-star/pinjamlab

### (a) Prediction for the Known-Buggy Method

I predict that the test for the known-buggy service implementation in Worked Example Step 3 will fail.

The bug is caused by keeping the active-loan count in memory instead of reading the current number of loan records from SQLite. A new LoanService instance may therefore use an outdated count and allow a member to exceed the loan quota.

The correct implementation should query the database on every borrow operation. The service must reject a new loan when the actual number of active loans has reached the member's limit.

### (b) Prediction for the Crafted Member ID

I predict that the vulnerable `findByMemberVulnerable()` method will return records belonging to other members because it inserts the supplied member ID directly into the SQL statement.

After fixing the method with a prepared statement and a bound parameter, the same input should be treated as ordinary data rather than SQL syntax.

Expected results:

| Method | Normal member search | Crafted member ID |
|---|---:|---:|
| Vulnerable method | 2 rows | 30 rows |
| Fixed method | 2 rows | 0 rows |

The fixed method should never expose other members' loan records through this input.

### (c) Prediction for the From-Scratch Runner

I predict that `tools/minirunner.py` will agree with pytest on `py/tests/test_runner_compat.py`, because these tests do not require pytest fixtures.

However, I expect the runners to differ when the minirunner is used with DAO, injection, or service tests. Those tests require the `db` fixture, while the minirunner calls test functions without arguments.

The first expected difference is therefore fixture injection: pytest supplies the database fixture, but the minimal runner does not implement a fixture system.

## Prediction and Evidence Integrity Note

This document was prepared after an initial test run had already taken place. Therefore, its Git commit timestamp cannot establish that the predictions were committed before the first evidence was collected.

The original test history is retained without rewriting timestamps or claiming an earlier commit.
