# PinjamLab Module 5 — Lab 1 Project Proposal

## 1.1 LoanDao Method Mapping

The project provides three DAO methods in both C++ and Python.

| Method | SQL operation | Parameterized | Transaction |
|---|---|---|---|
| save() | INSERT INTO loans | Yes | Yes |
| findByMember() / find_by_member() | SELECT loans WHERE member_id = ? | Yes | No explicit transaction |
| findByMemberVulnerable() / find_by_member_vulnerable() | SELECT using concatenated member ID | No | No explicit transaction |

The vulnerable method is `findByMemberVulnerable()` in C++ and `find_by_member_vulnerable()` in Python. It directly concatenates user input into SQL text.

The safe methods use bound parameters. The save method uses a transaction so a failed insert does not leave a partial operation.

## 1.2 Database Schema Proposal

The database contains three tables.

### members

- member_id: TEXT PRIMARY KEY
- name: TEXT NOT NULL
- max_loans: INTEGER NOT NULL CHECK (max_loans > 0)

The primary key uniquely identifies each member. The CHECK constraint ensures that the loan limit is positive.

### equipment

- tag: TEXT PRIMARY KEY
- model: TEXT NOT NULL
- daily_fine: INTEGER NOT NULL CHECK (daily_fine >= 0)
- state: TEXT NOT NULL CHECK (state IN ('AVAILABLE','LOANED','REPAIR'))

The primary key uniquely identifies equipment. The CHECK constraints prevent negative fines and invalid equipment states.

### loans

- loan_id: TEXT PRIMARY KEY
- tag: TEXT NOT NULL REFERENCES equipment(tag)
- member_id: TEXT NOT NULL REFERENCES members(member_id)
- days: INTEGER NOT NULL CHECK (days > 0)

The foreign keys ensure that every loan references existing equipment and a registered member. The CHECK constraint ensures that loan duration is positive.

An index on `loans(member_id)` improves member-loan lookup performance.

### Relationship and validation

One member can have multiple loan records, and one equipment item can appear in loan records over time. Each loan references one member and one equipment item.

Database constraints provide a second layer of protection. Application-level validation should remain because it gives users understandable errors before database operations. The database constraints protect data integrity even when data is inserted outside the application.

The constraints support the earlier project rules for valid member limits, valid equipment state, valid references, non-negative fines, and positive loan duration.

## 1.3 Proposed Additional DAO Query

### Query: totalFinesForMember

Proposed C++ signature:

`int totalFinesForMember(const std::string& memberId);`

Proposed Python signature:

`def total_fines_for_member(self, member_id: str) -> int:`

SQL:

```sql
SELECT COALESCE(SUM(l.days * e.daily_fine), 0)
FROM loans AS l
JOIN equipment AS e ON e.tag = l.tag
WHERE l.member_id = ?;
```

The query calculates the total fine amount for one member. It uses a bound member ID parameter and joins the loans and equipment tables.

### Three proposed tests

1. A member with loans receives the sum of each loan's duration multiplied by the equipment daily fine.
2. A member with no loans receives zero.
3. A member with no matching loans receives zero, even when another member has loans.

These tests verify normal results, empty results, and that loans belonging to other members are excluded.

## 1.4 Three Additional Database Tests

These tests cover database constraints not included in the five fixed service rules. All three tests have been implemented in both C++ and Python and passed in the test run.

### Test 1: Duplicate loan ID

Input: Insert loan `L-001` for member `M-101`, then attempt to insert another loan using the same ID `L-001`.

Expected result: The second insert is rejected by the PRIMARY KEY constraint. The original record remains unchanged.

### Test 2: Invalid equipment state

Input: Insert equipment `LP-001` with state `BROKEN`.

Expected result: The insert is rejected by the CHECK constraint because the state must be AVAILABLE, LOANED, or REPAIR.

### Test 3: Negative daily fine

Input: Insert equipment `LP-001` with `daily_fine = -500`.

Expected result: The insert is rejected by the CHECK constraint because daily_fine must be zero or greater.

Verification: The C++ DAO test suite passed all 12 tests, and the Python test suite passed all 24 tests. These results include the three additional constraint tests in each language.

## 1.5 Prediction Document

The predictions for the vulnerable method, the crafted member ID, and the minimal runner are recorded separately in:

`docs/PREDICTION.md`

The document also explains that it was prepared after an initial test run. Therefore, it does not claim that the prediction commit preceded the first evidence collection.

## 1.6 TalkTalk Incident Reflection

The TalkTalk incident demonstrates the importance of maintaining software security and understanding the systems that an organization exposes. The incident involved a vulnerability, a failure to apply an available security update for an extended period, and a lack of awareness about pages and systems that existed.

In my view, the most consequential issue was the failure to maintain and update vulnerable software. A known vulnerability can remain exploitable when security updates are not applied. However, the other issues also matter: an organization cannot protect systems it does not know exist, and it cannot respond effectively if it does not understand its exposed attack surface.

The equivalent risk in PinjamLab would be an unknown database access path or an overlooked DAO method that still builds SQL by concatenating user input. Even if the main application uses parameterized queries, an overlooked method or future feature could reintroduce the vulnerability.

The lesson is to review every database access path, use parameterized queries consistently, maintain clear documentation, and test security-sensitive code regularly.

