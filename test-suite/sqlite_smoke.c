#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sqlite3.h"

static void die(const char *msg, sqlite3 *db) {
	fprintf(stderr, "FAIL: %s", msg);
	if (db) {
		fprintf(stderr, " (%s)", sqlite3_errmsg(db));
	}
	fprintf(stderr, "\n");
	exit(1);
}

static void exec_sql(sqlite3 *db, const char *sql) {
	char *err = 0;
	int rc = sqlite3_exec(db, sql, 0, 0, &err);
	if (rc != SQLITE_OK) {
		fprintf(stderr, "FAIL SQL: %s -> %s\n", sql, err ? err : "unknown");
		if (err) sqlite3_free(err);
		exit(1);
	}
}

int main(void) {
	const char *ver = sqlite3_libversion();
	if (!ver || strlen(ver) == 0) {
		die("empty sqlite3_libversion", 0);
	}
	printf("SQLite version: %s\n", ver);

	sqlite3 *db = 0;
	if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
		die("sqlite3_open", db);
	}

	exec_sql(db,
		"CREATE TABLE users ("
		"  id INTEGER PRIMARY KEY,"
		"  name TEXT NOT NULL,"
		"  score REAL NOT NULL"
		");"
		"CREATE TABLE orders ("
		"  id INTEGER PRIMARY KEY,"
		"  user_id INTEGER NOT NULL,"
		"  amount INTEGER NOT NULL"
		");"
	);

	/* Insert users with prepared statement inside a transaction */
	exec_sql(db, "BEGIN;");
	sqlite3_stmt *ins_user = 0;
	if (sqlite3_prepare_v2(db, "INSERT INTO users(id, name, score) VALUES(?, ?, ?);", -1, &ins_user, 0) != SQLITE_OK) {
		die("prepare ins_user", db);
	}

	const char *names[3] = { "Alice", "Bob", "Carol" };
	double scores[3] = { 9.5, 7.25, 8.75 };
	for (int i = 0; i < 3; i++) {
		sqlite3_bind_int(ins_user, 1, i + 1);
		sqlite3_bind_text(ins_user, 2, names[i], -1, SQLITE_STATIC);
		sqlite3_bind_double(ins_user, 3, scores[i]);
		if (sqlite3_step(ins_user) != SQLITE_DONE) {
			die("step ins_user", db);
		}
		sqlite3_reset(ins_user);
	}
	sqlite3_finalize(ins_user);

	exec_sql(db,
		"INSERT INTO orders(user_id, amount) VALUES"
		"  (1, 100), (1, 250), (2, 75), (3, 400), (3, 50);"
	);
	exec_sql(db, "COMMIT;");

	/* Test JOIN + GROUP BY + ORDER BY + aggregates */
	const char *q =
		"SELECT u.name, u.score, COUNT(o.id), SUM(o.amount) "
		"FROM users u JOIN orders o ON u.id = o.user_id "
		"GROUP BY u.id "
		"ORDER BY SUM(o.amount) DESC;";

	sqlite3_stmt *stmt = 0;
	if (sqlite3_prepare_v2(db, q, -1, &stmt, 0) != SQLITE_OK) {
		die("prepare join query", db);
	}

	const char *exp_names[3] = { "Carol", "Alice", "Bob" };
	double exp_scores[3] = { 8.75, 9.5, 7.25 };
	int exp_counts[3] = { 2, 2, 1 };
	int exp_sums[3] = { 450, 350, 75 };

	int row = 0;
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		if (row >= 3) die("too many rows", db);
		const char *name = (const char *)sqlite3_column_text(stmt, 0);
		double score = sqlite3_column_double(stmt, 1);
		int cnt = sqlite3_column_int(stmt, 2);
		int total = sqlite3_column_int(stmt, 3);
		printf("row %d: name=%s score=%.2f count=%d sum=%d\n", row, name, score, cnt, total);
		if (!name || strcmp(name, exp_names[row]) != 0) die("name mismatch", db);
		if (score != exp_scores[row]) die("score mismatch", db);
		if (cnt != exp_counts[row]) die("count mismatch", db);
		if (total != exp_sums[row]) die("sum mismatch", db);
		row++;
	}
	if (row != 3) die("expected 3 rows", db);
	sqlite3_finalize(stmt);

	/* Test transaction ROLLBACK */
	exec_sql(db, "BEGIN;");
	exec_sql(db, "DELETE FROM orders WHERE user_id = 1;");
	exec_sql(db, "ROLLBACK;");

	if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM orders;", -1, &stmt, 0) != SQLITE_OK) {
		die("prepare count", db);
	}
	if (sqlite3_step(stmt) != SQLITE_ROW) die("step count", db);
	int order_count = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);
	if (order_count != 5) {
		fprintf(stderr, "FAIL: expected 5 orders after rollback, got %d\n", order_count);
		return 1;
	}

	if (sqlite3_close(db) != SQLITE_OK) {
		die("sqlite3_close", db);
	}
	printf("SQLITE SMOKE OK\n");
	return 0;
}
