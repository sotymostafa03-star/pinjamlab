
#ifndef PINJAMLAB_IO_LOAN_DAO_HPP
#define PINJAMLAB_IO_LOAN_DAO_HPP

// The DAO: every safe query below is parameterized, and save() runs inside
// a transaction. findByMemberVulnerable() exists ONLY as the exploit target
// for test_injection.cpp -- it is never called from anywhere else in this
// tree, exactly as a real vulnerable method would sit unnoticed until
// someone (Lab 2.2) deliberately attacks it.

#include "pinjamlab/domain/loan.hpp"
#include "pinjamlab/io/db.hpp"
#include "pinjamlab/io/stmt.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace pinjamlab::io {

class LoanDao {
    sqlite3* db_;  // owned by a Db RAII wrapper elsewhere, not here

public:
    explicit LoanDao(sqlite3* db) : db_(db) {}

    // Runs inside a transaction.
    void save(const domain::Loan& loan) {
        Db_exec(db_, "BEGIN;");
        try {
            Stmt st(db_, "INSERT INTO loans (loan_id, tag, member_id, days) "
                         "VALUES (?, ?, ?, ?)");
            st.bindText(1, loan.id());
            st.bindText(2, loan.tag());
            st.bindText(3, loan.memberId());
            st.bindInt(4, loan.days());
            (void)st.step();
        } catch (...) {
            Db_exec(db_, "ROLLBACK;");
            throw;
        }
        Db_exec(db_, "COMMIT;");
    }

    // Finds all loans belonging to one member.
    [[nodiscard]] std::vector<domain::Loan> findByMember(
        const std::string& memberId) {
        Stmt st(db_,
            "SELECT loan_id, tag, member_id, days "
            "FROM loans WHERE member_id = ?");
        st.bindText(1, memberId);
        return collect(st);
    }

    // Calculates the total fine for one member.
    // Returns zero when the member has no loans.
    [[nodiscard]] int totalFinesForMember(const std::string& memberId) {
        Stmt st(db_,
            "SELECT COALESCE(SUM(l.days * e.daily_fine), 0) "
            "FROM loans AS l "
            "JOIN equipment AS e ON e.tag = l.tag "
            "WHERE l.member_id = ?");

        st.bindText(1, memberId);

        if (!st.step()) {
            throw std::runtime_error(
                "total fines query returned no row");
        }

        return st.columnInt(0);
    }

    // THE SEEDED VULNERABILITY (Lab 2.2's exploit target).
    // Do not use this method in application logic.
    [[nodiscard]] std::vector<domain::Loan> findByMemberVulnerable(
        const std::string& memberId) {
        const std::string sql =
            "SELECT loan_id, tag, member_id, days FROM loans WHERE member_id = '"
            + memberId + "'";
        Stmt st(db_, sql);
        return collect(st);
    }

private:
    static void Db_exec(sqlite3* db, const std::string& sql) {
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::string msg = errMsg ? errMsg : "unknown error";
            sqlite3_free(errMsg);
            throw std::runtime_error("exec failed: " + msg);
        }
    }

    [[nodiscard]] static std::vector<domain::Loan> collect(Stmt& st) {
        std::vector<domain::Loan> out;
        while (st.step()) {
            out.emplace_back(st.columnText(0), st.columnText(1),
                             st.columnText(2), st.columnInt(3));
        }
        return out;
    }
};

}  // namespace pinjamlab::io

#endif  // PINJAMLAB_IO_LOAN_DAO_HPP
