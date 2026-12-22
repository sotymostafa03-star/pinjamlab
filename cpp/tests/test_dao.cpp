
// One behaviour per TEST_CASE, fresh in-memory database each.

#include "mini_catch.hpp"
#include "pinjamlab/io/db.hpp"
#include "pinjamlab/io/loan_dao.hpp"

using namespace pinjamlab;

static io::Db freshDb() {
    io::Db db(":memory:");
    db.execScript(io::readFile("sample-data/schema.sql"));
    return db;
}

TEST_CASE("save() then findByMember() returns exactly that member's loans") {
    io::Db db = freshDb();
    io::LoanDao dao(db.get());

    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('PR-014','Epson',35000,'AVAILABLE')");

    dao.save({"L-001", "LP-001", "M-101", 7});
    dao.save({"L-002", "PR-014", "M-102", 3});

    const auto found = dao.findByMember("M-101");

    REQUIRE(found.size() == 1);
    REQUIRE(found[0].id() == "L-001");
}

TEST_CASE("findByMember for a member with no loans returns empty") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");
    io::LoanDao dao(db.get());

    REQUIRE(dao.findByMember("M-101").empty());
}

TEST_CASE("the FK constraint rejects a loan for a non-existent member") {
    io::Db db = freshDb();
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");
    io::LoanDao dao(db.get());

    REQUIRE_THROWS_AS(dao.save({"L-001", "LP-001", "GHOST", 7}), std::runtime_error);
}

TEST_CASE("the FK constraint rejects a loan for a non-existent tag") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");
    io::LoanDao dao(db.get());

    REQUIRE_THROWS_AS(dao.save({"L-001", "GHOST-TAG", "M-101", 7}), std::runtime_error);
}

TEST_CASE("the CHECK(days > 0) constraint rejects a non-positive duration") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");
    io::LoanDao dao(db.get());

    REQUIRE_THROWS_AS(dao.save({"L-001", "LP-001", "M-101", 0}), std::runtime_error);
}

TEST_CASE("save() is transactional: a failed insert leaves no partial row") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");
    io::LoanDao dao(db.get());

    try {
        dao.save({"L-001", "LP-001", "M-101", -3});
    } catch (const std::runtime_error&) {
        // Expected: CHECK constraint rejects the insert.
    }

    REQUIRE(dao.findByMember("M-101").empty());
}

TEST_CASE("totalFinesForMember sums all matching loans") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',3)");
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('PR-014','Epson',35000,'AVAILABLE')");

    io::LoanDao dao(db.get());
    dao.save({"L-001", "LP-001", "M-101", 7});
    dao.save({"L-002", "PR-014", "M-101", 3});

    const int total = dao.totalFinesForMember("M-101");

    REQUIRE(total == 455000);
}

TEST_CASE("totalFinesForMember returns zero when member has no loans") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");

    io::LoanDao dao(db.get());

    REQUIRE(dao.totalFinesForMember("M-101") == 0);
}

TEST_CASE("totalFinesForMember ignores loans belonging to other members") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)");
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");

    io::LoanDao dao(db.get());
    dao.save({"L-001", "LP-001", "M-102", 2});

    REQUIRE(dao.totalFinesForMember("M-101") == 0);
}

TEST_CASE("the PRIMARY KEY constraint rejects a duplicate loan ID") {
    io::Db db = freshDb();
    db.exec("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',3)");
    db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
            "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')");
    io::LoanDao dao(db.get());

    dao.save({"L-001", "LP-001", "M-101", 5});

    REQUIRE_THROWS_AS(
        dao.save({"L-001", "LP-001", "M-101", 3}),
        std::runtime_error
    );
}

TEST_CASE("the CHECK constraint rejects an invalid equipment state") {
    io::Db db = freshDb();

    REQUIRE_THROWS_AS(
        db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
                "VALUES ('LP-001','ThinkPad',50000,'BROKEN')"),
        std::runtime_error
    );
}

TEST_CASE("the CHECK constraint rejects a negative daily fine") {
    io::Db db = freshDb();

    REQUIRE_THROWS_AS(
        db.exec("INSERT INTO equipment (tag, model, daily_fine, state) "
                "VALUES ('LP-001','ThinkPad',-500,'AVAILABLE')"),
        std::runtime_error
    );
}

int main() { return test_runner::runAll(); }
