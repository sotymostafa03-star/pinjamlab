
"""One behaviour per test, each with its own fresh database (conftest.py)."""
import sqlite3

import pytest

from pinjamlab.domain.loan import Loan
from pinjamlab.io.loan_dao import LoanDao


def test_find_by_member_returns_only_that_members_loans(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('PR-014','Epson',35000,'AVAILABLE')")
    dao = LoanDao(db)

    dao.save(Loan("L-001", "LP-001", "M-101", 7))
    dao.save(Loan("L-002", "PR-014", "M-102", 3))

    found = dao.find_by_member("M-101")

    assert len(found) == 1
    assert found[0].id == "L-001"


def test_find_by_member_with_no_loans_returns_empty(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    assert LoanDao(db).find_by_member("M-101") == []


def test_fk_constraint_rejects_a_loan_for_a_nonexistent_member(db):
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "GHOST", 7))


def test_fk_constraint_rejects_a_loan_for_a_nonexistent_tag(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "GHOST-TAG", "M-101", 7))


def test_check_constraint_rejects_a_non_positive_duration(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "M-101", 0))


def test_save_is_transactional_a_failed_insert_leaves_no_partial_row(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "M-101", -3))
    assert dao.find_by_member("M-101") == []


def test_total_fines_for_member_sums_all_matching_loans(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',3)")
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('PR-014','Epson',35000,'AVAILABLE')")
    dao = LoanDao(db)

    dao.save(Loan("L-001", "LP-001", "M-101", 7))
    dao.save(Loan("L-002", "PR-014", "M-101", 3))

    total = dao.total_fines_for_member("M-101")

    assert total == 455000


def test_total_fines_for_member_returns_zero_without_loans(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")

    total = LoanDao(db).total_fines_for_member("M-101")

    assert total == 0


def test_total_fines_for_member_ignores_other_members_loans(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)

    dao.save(Loan("L-001", "LP-001", "M-102", 2))

    total = dao.total_fines_for_member("M-101")

    assert total == 0


def test_duplicate_loan_id_is_rejected_by_primary_key(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',3)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)

    dao.save(Loan("L-001", "LP-001", "M-101", 5))

    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "M-101", 3))


def test_invalid_equipment_state_is_rejected_by_check_constraint(db):
    with pytest.raises(sqlite3.IntegrityError):
        db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
                   "VALUES ('LP-001','ThinkPad',50000,'BROKEN')")


def test_negative_daily_fine_is_rejected_by_check_constraint(db):
    with pytest.raises(sqlite3.IntegrityError):
        db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
                   "VALUES ('LP-001','ThinkPad',-500,'AVAILABLE')")
