// ZephyrFsChunks on the pinned LittleFS: a 32 x 4 KB volume laid out like a
// companion's internal /lfs (GH #131).
#include "test.h"
#include "host_fs.h"
#include "ZephyrFsChunks.h"

#include <zephyr/fs/fs.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr size_t REC = 152;
constexpr const char *BASE = "/lfs/contacts3";
constexpr const char *MARKER = "/lfs/contacts3.mig";
using Rec = std::array<uint8_t, REC>;
using List = std::vector<Rec>;

Rec makeRec(uint32_t id, uint8_t gen = 0)
{
	Rec r;
	for (size_t i = 0; i < REC; i++) r[i] = (uint8_t)(id * 7u + i * 13u + gen * 31u);
	std::memcpy(r.data(), &id, sizeof(id));
	return r;
}

uint32_t idOf(const uint8_t *r)
{
	uint32_t id;
	std::memcpy(&id, r, sizeof(id));
	return id;
}

List makeList(uint32_t n, uint8_t gen = 0)
{
	List l;
	for (uint32_t i = 0; i < n; i++) l.push_back(makeRec(i, gen));
	return l;
}

std::string chunk(uint32_t idx)
{
	char buf[48];
	CHECK(zephcore_chunks_path(buf, sizeof(buf), BASE, idx));
	return buf;
}

bool exists(const std::string& path)
{
	fs_dirent ent;
	return fs_stat(path.c_str(), &ent) == 0;
}

size_t sizeOf(const std::string& path)
{
	fs_dirent ent;
	CHECK(fs_stat(path.c_str(), &ent) == 0);
	return ent.size;
}

bool writeBytes(const char *path, const uint8_t *data, size_t len)
{
	fs_file_t f;
	fs_file_t_init(&f);
	if (fs_open(&f, path, FS_O_CREATE | FS_O_WRITE) < 0) return false;
	bool ok = fs_write(&f, data, len) == (ssize_t)len;
	ok = fs_sync(&f) == 0 && ok;
	fs_close(&f);
	return ok;
}

void writeList(const char *path, const List& l)
{
	CHECK(writeBytes(path, l.empty() ? nullptr : l[0].data(), l.size() * REC));
}

// The other files of a companion /lfs: identity, prefs, channels, advert blobs.
void makeVolume()
{
	host_fs_format();
	const std::vector<uint8_t> fill(40 * 68, 0x5A);
	CHECK(writeBytes("/lfs/_main.id", fill.data(), 96));
	CHECK(writeBytes("/lfs/prefs.json", fill.data(), 1200));
	CHECK(writeBytes("/lfs/channels2", fill.data(), 40 * 68));
	std::vector<uint8_t> blobs(20 * 178, 0);
	CHECK(writeBytes("/lfs/adv_blobs", blobs.data(), blobs.size()));
}

unsigned long freeBlocks()
{
	struct fs_statvfs st;
	CHECK(fs_statvfs("/lfs", &st) == 0);
	return st.f_bfree;
}

bool keepAll(void *ctx, const uint8_t *rec)
{
	Rec r;
	std::memcpy(r.data(), rec, REC);
	static_cast<List *>(ctx)->push_back(r);
	return true;
}

// As CompanionMesh::onContactLoaded: a record whose key is already loaded is dropped.
bool keepFirst(void *ctx, const uint8_t *rec)
{
	auto *l = static_cast<List *>(ctx);
	for (const Rec& r : *l) if (idOf(r.data()) == idOf(rec)) return true;
	return keepAll(ctx, rec);
}

List load(bool dedupe = false)
{
	List l;
	zephcore_chunks_load(BASE, REC, dedupe ? keepFirst : keepAll, &l);
	return l;
}

bool nextRec(void *ctx, uint32_t *pos, uint8_t *rec)
{
	const List *l = static_cast<const List *>(ctx);
	if (*pos >= l->size()) return false;
	std::memcpy(rec, (*l)[*pos].data(), REC);
	(*pos)++;
	return true;
}

bool save(const List& l)
{
	uint32_t count = 0;
	bool ok = zephcore_chunks_save(BASE, REC, nextRec, const_cast<List *>(&l), &count);
	return ok && count == l.size();
}

std::vector<uint8_t> snapshot()
{
	return std::vector<uint8_t>(host_fs_image(), host_fs_image() + host_fs_image_size());
}

void restore(const std::vector<uint8_t>& image)
{
	std::memcpy(host_fs_image(), image.data(), image.size());
	host_fs_remount();
}

// About 100 cut points spread over an operation of total program/erase steps.
long cutStep(long total) { return total / 100 > 0 ? total / 100 : 1; }

}  // namespace

TEST(chunks_fixture_issue_131, "UNIT-CHUNK-001", "Rewriting a 350-contact file in place fails on this volume (the bug)") {
	makeVolume();
	const List old = makeList(350);
	writeList(BASE, old);
	const List changed = makeList(350, 1);
	fs_file_t f;
	fs_file_t_init(&f);
	CHECK(fs_open(&f, BASE, FS_O_WRITE) == 0);
	bool ok = true;
	for (const Rec& r : changed) ok = ok && fs_write(&f, r.data(), REC) == (ssize_t)REC;
	ok = ok && fs_truncate(&f, changed.size() * REC) == 0;
	ok = fs_sync(&f) == 0 && ok;
	fs_close(&f);
	CHECK(!ok);
	host_fs_remount();
	CHECK(load() == old);
}

TEST(chunks_migrate_then_change, "UNIT-CHUNK-002", "350 migrated contacts keep their order; a later change survives a reboot") {
	makeVolume();
	List l = makeList(350);
	writeList(BASE, l);
	CHECK(zephcore_chunks_migrate(BASE, REC));
	CHECK(!exists(BASE));
	CHECK(!exists(MARKER));
	for (uint32_t i = 0; i < 13; i++) CHECK(sizeOf(chunk(i)) == 26 * REC);
	CHECK(sizeOf(chunk(13)) == 12 * REC);
	CHECK(!exists(chunk(14)));
	host_fs_remount();
	CHECK(load() == l);
	l[100] = makeRec(100, 9);
	CHECK(save(l));
	host_fs_remount();
	CHECK(load() == l);
}

TEST(chunks_save_writes_changed_only, "UNIT-CHUNK-003", "A save rewrites only the chunks whose bytes changed") {
	makeVolume();
	List l = makeList(350);
	long before = host_fs_ops();
	CHECK(save(l));
	long full = host_fs_ops() - before;
	before = host_fs_ops();
	CHECK(save(l));
	CHECK(host_fs_ops() == before);
	l[200] = makeRec(200, 3);
	before = host_fs_ops();
	CHECK(save(l));
	CHECK(host_fs_ops() - before < full / 5);
	host_fs_remount();
	CHECK(load() == l);
}

TEST(chunks_migrate_power_cut, "UNIT-CHUNK-004", "A power cut anywhere in a migration loses and repeats nothing") {
	makeVolume();
	const List l = makeList(350);
	writeList(BASE, l);
	const std::vector<uint8_t> image = snapshot();
	long before = host_fs_ops();
	CHECK(zephcore_chunks_migrate(BASE, REC));
	const long total = host_fs_ops() - before;
	for (long cut = 0; cut <= total; cut += cutStep(total)) {
		restore(image);
		host_fs_cut_after(cut);
		zephcore_chunks_migrate(BASE, REC);
		host_fs_remount();
		CHECK(load() == l);
		CHECK(zephcore_chunks_migrate(BASE, REC));
		host_fs_remount();
		CHECK(load() == l);
		CHECK(!exists(BASE));
		CHECK(!exists(MARKER));
	}
}

TEST(chunks_save_power_cut, "UNIT-CHUNK-005", "A power cut in a save after a delete keeps every remaining contact once") {
	makeVolume();
	const List l = makeList(350);
	CHECK(save(l));
	List after = l;
	after.erase(after.begin() + 3);
	const std::vector<uint8_t> image = snapshot();
	long before = host_fs_ops();
	CHECK(save(after));
	const long total = host_fs_ops() - before;
	for (long cut = 0; cut <= total; cut += cutStep(total)) {
		restore(image);
		host_fs_cut_after(cut);
		save(after);
		host_fs_remount();
		List got = load(true);
		for (size_t i = 0; i < got.size(); i++) {
			if (idOf(got[i].data()) == 3) {
				got.erase(got.begin() + (long)i);
				break;
			}
		}
		CHECK(got == after);
		CHECK(save(after));
		host_fs_remount();
		CHECK(load() == after);
	}
}

TEST(chunks_migrate_no_space, "UNIT-CHUNK-006", "No free block: the migration stops and nothing is lost; one free block is enough") {
	makeVolume();
	const List l = makeList(350);
	writeList(BASE, l);
	fs_file_t f;
	fs_file_t_init(&f);
	CHECK(fs_open(&f, "/lfs/filler", FS_O_CREATE | FS_O_WRITE) == 0);
	const std::vector<uint8_t> fill(512, 0xA5);
	while (fs_write(&f, fill.data(), fill.size()) == (ssize_t)fill.size() && fs_sync(&f) == 0) {}
	fs_close(&f);
	CHECK(freeBlocks() == 1);
	CHECK(writeBytes("/lfs/last", fill.data(), 100));
	CHECK(freeBlocks() == 0);
	CHECK(!zephcore_chunks_migrate(BASE, REC));
	host_fs_remount();
	CHECK(load() == l);
	CHECK(fs_unlink("/lfs/last") == 0);
	CHECK(freeBlocks() == 1);
	CHECK(zephcore_chunks_migrate(BASE, REC));
	host_fs_remount();
	CHECK(load() == l);
}

TEST(chunks_stale_after_downgrade, "UNIT-CHUNK-007", "Chunks older than a single contacts file are not mixed into it") {
	makeVolume();
	CHECK(save(makeList(60, 1)));
	const List older = makeList(30, 2);
	writeList(BASE, older);
	CHECK(load() == older);
	CHECK(zephcore_chunks_migrate(BASE, REC));
	host_fs_remount();
	CHECK(load() == older);
	CHECK(exists(chunk(1)));
	CHECK(!exists(chunk(2)));
}

TEST(chunks_shrink, "UNIT-CHUNK-008", "A shorter list removes the chunks past its end") {
	makeVolume();
	CHECK(save(makeList(350)));
	CHECK(save(makeList(20)));
	CHECK(exists(chunk(0)));
	CHECK(!exists(chunk(1)));
	CHECK(load() == makeList(20));
	CHECK(save(List{}));
	CHECK(!exists(chunk(0)));
	CHECK(load().empty());
}

TEST(chunks_downgrade_cut, "REVIEW-CHUNK-001", "Interrupted cleanup after downgrade must not restore stale contacts") {
	makeVolume();
	CHECK(save(makeList(81, 1)));
	const List current = makeList(10, 2);
	writeList(BASE, current);
	const auto image = snapshot();
	const long start = host_fs_ops();
	CHECK(zephcore_chunks_migrate(BASE, REC));
	const long total = host_fs_ops() - start;
	for (long cut = 0; cut <= total; ++cut) {
		restore(image);
		host_fs_cut_after(cut);
		zephcore_chunks_migrate(BASE, REC);
		host_fs_remount();
		CHECK(zephcore_chunks_migrate(BASE, REC));
		host_fs_remount();
		const auto got = load();
		if (got != current) fprintf(stderr, "cut=%ld/%ld records=%zu\n", cut, total, got.size());
		CHECK(got == current);
	}
}

TEST(chunks_shrink_cut, "REVIEW-CHUNK-002", "Removing contacts after interrupted shrink removes every old chunk") {
	makeVolume();
	CHECK(save(makeList(81)));
	const auto image = snapshot();
	const List shorter = makeList(10);
	const long start = host_fs_ops();
	CHECK(save(shorter));
	const long total = host_fs_ops() - start;
	for (long cut = 0; cut <= total; ++cut) {
		restore(image);
		host_fs_cut_after(cut);
		save(shorter);
		host_fs_remount();
		CHECK(save(List{}));
		host_fs_remount();
		CHECK(load().empty());
		for (unsigned i = 0; i < 3; ++i) {
			if (exists(chunk(i))) fprintf(stderr, "cut=%ld/%ld stale=%u\n", cut, total, i);
			CHECK(!exists(chunk(i)));
		}
	}
}

TEST(chunks_limits, "UNIT-CHUNK-009", "Contact limits and block boundaries survive migration, edits and repeat boots") {
	constexpr size_t k = HOST_FS_BLOCK_SIZE / REC;
	for (unsigned n : {0u, 1u, 12u, 25u, 26u, 27u, 50u, 54u, 110u, 120u, 140u, 280u, 300u, 350u, 450u, 510u}) {
		makeVolume();
		List expected = makeList(n);
		writeList(BASE, expected);
		host_fs_remount();
		CHECK(zephcore_chunks_migrate(BASE, REC));
		host_fs_remount();
		CHECK(!exists(BASE) && !exists(MARKER));
		CHECK(load() == expected);
		const unsigned chunks = (n + k - 1) / k;
		for (unsigned i = 0; i < chunks; ++i) {
			const auto records = i + 1 == chunks ? n - i * k : k;
			CHECK(sizeOf(chunk(i)) == records * REC);
		}
		CHECK(!exists(chunk(chunks)));
		if (n > 0) expected.back() = makeRec(n - 1, 1);
		CHECK(save(expected));
		host_fs_remount();
		const auto before = host_fs_ops();
		CHECK(zephcore_chunks_migrate(BASE, REC));
		CHECK(load() == expected);
		CHECK(save(expected));
		CHECK(host_fs_ops() == before);
	}
}

TEST(chunks_partial_tail, "UNIT-CHUNK-010", "Incomplete trailing bytes never produce a contact or mask the next chunk") {
	makeVolume();
	const auto records = makeList(56);
	const auto *bytes = reinterpret_cast<const uint8_t *>(records.data());
	CHECK(writeBytes(BASE, bytes, 55 * REC + REC - 1));
	CHECK(zephcore_chunks_migrate(BASE, REC));
	host_fs_remount();
	CHECK(load() == makeList(55));
	CHECK(fs_unlink(chunk(1).c_str()) == 0);
	CHECK(writeBytes(chunk(1).c_str(), bytes + 26 * REC, 26 * REC - 1));
	host_fs_remount();
	List expected = makeList(55);
	expected.erase(expected.begin() + 51);
	CHECK(load() == expected);
	CHECK(save(records));
	host_fs_remount();
	CHECK(load() == records);
}

TEST(chunks_skip_transients, "UNIT-CHUNK-011", "A replayed source cursor skips transient entries across chunk boundaries") {
	makeVolume();
	List source = makeList(120);
	auto next = [](void *ctx, uint32_t *pos, uint8_t *rec) {
		while (nextRec(ctx, pos, rec)) {
			if (idOf(rec) % 3 != 0) return true;
		}
		return false;
	};
	List expected;
	for (unsigned i = 0; i < source.size(); ++i) {
		if (i % 3 != 0) expected.push_back(source[i]);
	}
	uint32_t count;
	CHECK(zephcore_chunks_save(BASE, REC, next, &source, &count));
	CHECK(count == expected.size());
	host_fs_remount();
	CHECK(load() == expected);
	source[41] = makeRec(41, 2);
	expected[27] = source[41];
	CHECK(zephcore_chunks_save(BASE, REC, next, &source, &count));
	CHECK(count == expected.size());
	host_fs_remount();
	CHECK(load() == expected);
}

TEST(chunks_stop, "UNIT-CHUNK-012", "A full sink stops at its limit before and after migration without rewriting storage") {
	makeVolume();
	const auto records = makeList(350);
	writeList(BASE, records);
	auto accept = [](void *ctx, const uint8_t *rec) {
		keepAll(ctx, rec);
		return static_cast<List *>(ctx)->size() < 110;
	};
	for (int pass = 0; pass < 2; ++pass) {
		if (pass) CHECK(zephcore_chunks_migrate(BASE, REC));
		List got;
		CHECK(zephcore_chunks_load(BASE, REC, accept, &got) == 110);
		CHECK(got == makeList(110));
		host_fs_remount();
		CHECK(load() == records);
	}
}

TEST(chunks_sparse_cleanup, "UNIT-CHUNK-013", "Saving removes sparse tails and abandoned temps, leaving unrelated files intact") {
	makeVolume();
	const List contacts = makeList(28);
	CHECK(save(contacts));
	for (unsigned i : {3u, 42u, 1000u}) writeList(chunk(i).c_str(), makeList(1));
	for (unsigned i : {0u, 2u, 9u}) writeList((chunk(i) + ".tmp").c_str(), makeList(1));
	const char *other[] = {"/lfs/contacts30.003", "/lfs/contacts3.04", "/lfs/contacts3.0004",
		"/lfs/contacts3.004.bak", "/lfs/contacts3.005.tmpx", "/lfs/contacts3.4294967296"};
	for (auto path : other) writeList(path, makeList(1));
	CHECK(fs_mkdir("/lfs/contacts3.006") == 0);
	CHECK(save(contacts));
	host_fs_remount();
	CHECK(load() == contacts);
	for (unsigned i : {3u, 42u, 1000u}) CHECK(!exists(chunk(i)));
	for (unsigned i : {0u, 2u, 9u}) CHECK(!exists(chunk(i) + ".tmp"));
	for (auto path : other) CHECK(sizeOf(path) == REC);
	CHECK(exists("/lfs/contacts3.006"));
}

TEST(chunks_remove_sparse, "UNIT-CHUNK-014", "Remove-all cleans a sparse interrupted migration and remains idempotent") {
	makeVolume();
	writeList(BASE, makeList(1));
	writeList(MARKER, List{});
	writeList(chunk(2).c_str(), makeList(3));
	writeList((chunk(7) + ".tmp").c_str(), makeList(1));
	CHECK(zephcore_chunks_remove_all(BASE));
	host_fs_remount();
	CHECK(!exists(BASE) && !exists(MARKER));
	CHECK(!exists(chunk(2)) && !exists(chunk(7) + ".tmp"));
	CHECK(zephcore_chunks_remove_all(BASE));
}

TEST(chunks_metadata_errors, "UNIT-CHUNK-015", "A failed probe cannot discard an interrupted migration or report cleanup success") {
	const List contacts = makeList(35);
	for (auto path : {BASE, MARKER}) {
		makeVolume();
		writeList(BASE, List(contacts.begin(), contacts.begin() + 26));
		writeList(MARKER, List{});
		writeList(chunk(1).c_str(), List(contacts.begin() + 26, contacts.end()));
		host_fs_fail_stat(path);
		CHECK(!zephcore_chunks_migrate(BASE, REC));
		host_fs_remount();
		CHECK(load() == contacts);
		CHECK(zephcore_chunks_migrate(BASE, REC));
		CHECK(load() == contacts);
	}
	host_fs_fail_readdir();
	CHECK(!save(List{}));
	CHECK(load() == contacts);
	CHECK(save(List{}));
	CHECK(load().empty());
}

TEST(chunks_sparse_retry, "UNIT-CHUNK-016", "An interrupted cleanup of pre-existing holes resumes before a downgrade migration") {
	makeVolume();
	const auto current = makeList(28, 2);
	writeList(BASE, current);
	writeList(chunk(2).c_str(), makeList(4, 1));
	writeList(chunk(6).c_str(), makeList(3, 1));
	writeList((chunk(8) + ".tmp").c_str(), makeList(2));
	const auto image = snapshot();
	const long start = host_fs_ops();
	CHECK(zephcore_chunks_migrate(BASE, REC));
	const long total = host_fs_ops() - start;
	for (long cut = 0; cut <= total; ++cut) {
		restore(image);
		host_fs_cut_after(cut);
		zephcore_chunks_migrate(BASE, REC);
		host_fs_remount();
		CHECK(load() == current);
		CHECK(zephcore_chunks_migrate(BASE, REC));
		host_fs_remount();
		CHECK(load() == current);
		CHECK(!exists(chunk(2)) && !exists(chunk(6)) && !exists(chunk(8) + ".tmp"));
	}
}
