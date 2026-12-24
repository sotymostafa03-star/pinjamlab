"""Loan DAO with parameterized queries and transactional writes."""
from __future__ import annotations

import sqlite3

from ..domain.loan import Loan


class LoanDao:
    def __init__(self, db: sqlite3.Connection) -> None:
        self._db = db

    def find_by_member(self, member_id: str) -> list[Loan]:
        """Return all loans for the given member ID."""
        rows = self._db.execute(
            "SELECT loan_id, tag, member_id, days FROM loans WHERE member_id = ?",
            (member_id,),
        )
        return [Loan(r[0], r[1], r[2], r[3]) for r in rows]

    def total_fines_for_member(self, member_id: str) -> int:
        """Return the total fine for a member, or zero when there are no loans."""
        row = self._db.execute(
            "SELECT COALESCE(SUM(l.days * e.daily_fine), 0) "
            "FROM loans AS l "
            "JOIN equipment AS e ON e.tag = l.tag "
            "WHERE l.member_id = ?",
            (member_id,),
        ).fetchone()

        return int(row[0])

    def save(self, loan: Loan) -> None:
        with self._db:
            self._db.execute(
                "INSERT INTO loans (loan_id, tag, member_id, days) "
                "VALUES (?, ?, ?, ?)",
                (loan.id, loan.tag, loan.member_id, loan.days),
            )

    def find_by_member_vulnerable(self, member_id: str) -> list[Loan]:
        """Seeded SQL injection vulnerability for the regression test only."""
        sql = (
            "SELECT loan_id, tag, member_id, days "
            f"FROM loans WHERE member_id = '{member_id}'"
        )
        rows = self._db.execute(sql)
        return [Loan(r[0], r[1], r[2], r[3]) for r in rows]
