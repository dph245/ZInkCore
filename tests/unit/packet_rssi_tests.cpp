#include "test.h"
#include "mesh/RxCrcHistory.h"
#include "rx_crc_reference.h"
#include "NodePrefs.h"
#include <algorithm>
#include <cerrno>
#include <cstring>

namespace {
struct Chip {
	int8_t last_snr_x4, last_signal_rssi;
	unsigned reads;
	int error;

	int read(uint8_t *buf, unsigned len)
	{
		CHECK(len == 3);
		++reads;
		buf[0] = 213;
		buf[1] = 215;
		buf[2] = 233;
		return error;
	}
};
#define sx126x_hal_read_cmd(dev, cmd, buf, len) data->read(buf, len)
#define atomic_get(p) (*(p))
#define atomic_set(p, v) (*(p) = (v))

struct device {
	uint32_t seq, h1;
};
struct Ops { bool last_signal_rssi; };
struct RxOps {
	int8_t (*last_signal_rssi)(const device*) = nullptr;
	int8_t (*last_snr_x4)(const device*) = nullptr;
	bool (*last_rx_crc)(const device*, uint16_t, uint32_t*, uint32_t*) = nullptr;
};
namespace mesh {
using ::mesh::RxCrcHistory;
static Ops kLoRaRadioOps{true};
}

struct CommonCLI {
	NodePrefs *_prefs;
	unsigned writes = 0;
	CommonCLI *_callbacks = this;
	void savePrefs() { ++writes; }
	bool handleRssiCmd(uint32_t, const char *, char *);
};

struct LoRaRadio {
	struct RxPacket {
		uint8_t data[256];
		uint16_t len;
		int16_t rssi;
		int8_t snr_x4, signal_rssi;
		::mesh::RxCrcStamp crc{};
	};
	static constexpr int RX_RING_SIZE = 3;
	RxPacket _rx_ring[3] = {{{1}, 1, -106, -40, -116}, {{2}, 1, -106, -8, -108}, {}};
	::mesh::RxCrcHistory _rx_crc{};
	::mesh::RxCrcHistory &rxCrcHistory() { return _rx_crc; }
	int _rx_head = 2, _rx_tail = 0;
	float _last_rssi = 0, _last_snr = 0;
	RxOps _ops{[](const device*) -> int8_t { return -116; }};
	int _diag_delivered = 0, _diag_ring_drop = 0, _packets_recv_errors = 0, _packets_recv = 0;
	void (*_rx_cb)(void*) = nullptr;
	void *_rx_cb_user_data = nullptr;
	LoRaRadio *_board = this;
	void onPacketReceived() {}
	void noteRxAfterLbtBusy() {}
	void noteRxEnd(uint16_t, int16_t, int8_t) {}
	static void rxCallbackStatic(const device*, uint8_t*, uint16_t, int16_t, int8_t, void*);
	NodePrefs *_prefs = nullptr;
	void printRxEnds() {}
	int recvRaw(uint8_t *, int);
};

struct CompanionMesh {
	static constexpr int MAX_FRAME_SIZE = 176;
	static constexpr int PUSH_CODE_LOG_RX_DATA = 136;
	unsigned _diag_raw_too_long = 0, pushes = 0;
	void logRxRaw(float, float, const uint8_t*, int);
	LoRaRadio *_radio = nullptr;
	bool connected = true, accept = true;
	uint8_t frame[MAX_FRAME_SIZE]{};
	size_t written = 0;
	struct Serial {
		CompanionMesh *owner;
		bool isConnected() const { return owner->connected; }
		size_t writeFrame(const uint8_t *data, size_t len) {
			CHECK(len <= sizeof(owner->frame));
			memcpy(owner->frame, data, len);
			owner->written = len;
			++owner->pushes;
			return owner->accept ? len : 0;
		}
	} serial{this};
	Serial *_serial = &serial;
	bool writeFrame(const uint8_t *, size_t);
	void sendPush(uint8_t, const uint8_t *, size_t);
};

#define CONFIG_LORA_LR11XX_RX_DIAG 1
#define CONFIG_LORA_LR11XX_RX_DIAG_CRC32 1
#define atomic_inc(p) (++*(p))
#define LOG_DBG(...)
#define LOG_WRN(...)
#define CLAMP(x, a, b) std::clamp(x, a, b)
#include "packet_rssi.inc"

struct CrcFixture {
	NodePrefs prefs{};
	LoRaRadio radio;
	device dev{};
	uint8_t bytes[10] = "123456789";
	uint8_t out[9]{};

	CrcFixture()
	{
		radio._prefs = &prefs;
		radio._rx_head = radio._rx_tail = 0;
		radio._ops.last_rx_crc = [](const device *d, uint16_t, uint32_t *seq, uint32_t *h1) {
			*seq = d->seq;
			*h1 = d->h1;
			return true;
		};
	}
	void push(uint32_t seq, uint32_t h1 = 0xcbf43926)
	{
		dev = {seq, h1};
		LoRaRadio::rxCallbackStatic(&dev, bytes, 9, -107, -10, &radio);
	}
};

TEST(rx_crc_boundaries, "UNIT-RSSI-006", "CRC comparisons distinguish pre-copy, queued and truncated data")
{
	CrcFixture f;
	auto &h = f.radio._rx_crc;
	f.push(0);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && !memcmp(f.out, f.bytes, 9));
	const auto &e = h.entries[0];
	CHECK(e.stamp.h1_valid && !e.stamp.seq && e.stamp.h1 == 0xcbf43926);
	CHECK(e.stamp.h1 == e.stamp.h2 && e.stamp.h2 == e.h3);
	f.bytes[4] ^= 1;
	f.push(1);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.mismatch12 == 1 && !h.mismatch23);
	f.bytes[4] ^= 1;
	f.push(2);
	f.radio._rx_ring[f.radio._rx_tail].data[8] ^= 1;
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.mismatch12 == 1 && h.mismatch23 == 1);
	f.push(3);
	CHECK(f.radio.recvRaw(f.out, 5) == 5 && h.truncated == 1 && h.mismatch23 == 1);
	CHECK(h.entries[3].delivered_len == 5 && h.entries[3].queued_len == 9);
	f.push(4, 0);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.mismatch12 == 2 && !h.missing_h1);
	f.radio._ops.last_rx_crc = nullptr;
	f.push(5);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.missing_h1 == 1 && !h.entries[5].stamp.h1_valid);
	CHECK(!f.radio.recvRaw(f.out, 9) && h.count == 6);
}

TEST(rx_crc_wrap, "UNIT-RSSI-007", "CRC stamps follow queued packets across drops, sequence wrap and history overwrite")
{
	CrcFixture f;
	auto &h = f.radio._rx_crc;
	f.push(UINT32_MAX);
	f.push(0);
	f.push(1);
	CHECK(f.radio._diag_ring_drop == 1 && !h.count);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.entries[0].stamp.seq == UINT32_MAX);
	f.push(2);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.entries[1].stamp.seq == 0);
	CHECK(f.radio.recvRaw(f.out, 9) == 9 && h.entries[2].stamp.seq == 2);
	for (unsigned i = 3; i < 35; ++i) {
		f.push(i);
		CHECK(f.radio.recvRaw(f.out, 9) == 9);
	}
	CHECK(h.count == 32 && h.overwritten == 3 && h.next == 3);
	CHECK(h.entries[3].stamp.seq == 3 && h.entries[2].stamp.seq == 34);
	CHECK(!h.missing_h1 && !h.mismatch12 && !h.mismatch23 && !h.truncated);
}

TEST(rx_diag_delivery, "UNIT-RSSI-004", "Ring overflow, radio errors and dequeued frames are counted separately")
{
	NodePrefs prefs{};
	LoRaRadio r;
	r._prefs = &prefs;
	uint8_t byte = 3;
	LoRaRadio::rxCallbackStatic(nullptr, nullptr, 0, 0, 0, &r);
	CHECK(r._packets_recv_errors == 1 && r._diag_ring_drop == 0);
	LoRaRadio::rxCallbackStatic(nullptr, &byte, 1, -106, -10, &r);
	CHECK(r._packets_recv_errors == 2 && r._diag_ring_drop == 1 && r._diag_delivered == 0);
	CHECK(r.recvRaw(&byte, 1) == 1 && byte == 1);
	byte = 3;
	LoRaRadio::rxCallbackStatic(nullptr, &byte, 1, -106, -10, &r);
	CHECK(r.recvRaw(&byte, 1) == 1 && byte == 2);
	CHECK(r.recvRaw(&byte, 1) == 1 && byte == 3);
	CHECK(!r.recvRaw(&byte, 1) && r._diag_delivered == 3 && r._packets_recv == 1);
}

TEST(rx_diag_push, "UNIT-RSSI-005", "Only oversized raw frames increment the Companion size counter")
{
	CompanionMesh m;
	LoRaRadio radio;
	m._radio = &radio;
	auto &h = radio._rx_crc;
	uint8_t bytes[174] = {};
	bytes[172] = 42;
	h.record({}, crc32_ieee(bytes, 173), 173, 173);
	m.logRxRaw(-10, -106, bytes, 173);
	CHECK(m.written == 176 && m.frame[175] == 42 && m.frame[0] == 136);
	CHECK(h.current().h4_valid && h.current().push_len == 173 && !h.mismatch34);
	CHECK(m.pushes == 1 && m._diag_raw_too_long == 0);
	h.record({}, 0, 174, 174);
	m.logRxRaw(-10, -106, bytes, 174);
	CHECK(!h.current().h4_valid && h.current().push == mesh::RxCrcHistory::Push::Oversize);
	CHECK(m.pushes == 1 && m._diag_raw_too_long == 1);
}

TEST(rx_crc_frame, "UNIT-RSSI-008", "H4 covers final RF bytes independently of metadata and queued arrivals")
{
	CrcFixture f;
	CompanionMesh m;
	m._radio = &f.radio;
	auto &h = f.radio._rx_crc;
	f.push(UINT32_MAX);
	for (unsigned i = 0; i < 3; ++i) {
		CHECK(f.radio.recvRaw(f.out, 9) == 9);
		f.push(i);
		if (i == 2) f.out[8] ^= 1;
		m.logRxRaw(-10 + (int)i, -106 + (int)i, f.out, 9);
		const auto &e = h.entries[i];
		CHECK(e.stamp.seq == i - 1 && e.h4_valid && e.push_len == 9);
		CHECK(e.push == mesh::RxCrcHistory::Push::Accepted);
		CHECK(m.written == 12 && m.frame[0] == 136 && !memcmp(m.frame + 3, f.out, 9));
		CHECK((int8_t)m.frame[1] == -40 + 4 * (int)i && (int8_t)m.frame[2] == -106 + (int)i);
		CHECK(e.h4 == crc32_ieee(m.frame + 3, 9) && (e.h4 == e.h3) == (i != 2));
	}
	CHECK(h.mismatch34 == 1 && h.accepted == 3 && m.pushes == 3);
}

TEST(rx_crc_transport, "UNIT-RSSI-009", "Skipped raw hooks, disconnected and rejected pushes stay distinct across wrap")
{
	using Push = mesh::RxCrcHistory::Push;
	CrcFixture f;
	CompanionMesh m;
	m._radio = &f.radio;
	auto &h = f.radio._rx_crc;
	for (unsigned i = 0; i < 35; ++i) {
		f.push(i);
		CHECK(f.radio.recvRaw(f.out, 9) == 9);
		CHECK(!h.current().h4_valid && h.current().push == Push::Unobserved);
		if (i == 32) continue;  // AX.25 bypasses logRxRaw
		m.connected = i != 33;
		m.accept = i != 34;
		m.logRxRaw(1, -70, f.out, 9);
	}
	m.sendPush(0x80, nullptr, 0);
	CHECK(h.entries[0].push == Push::Unobserved && !h.entries[0].h4_valid);
	CHECK(h.entries[1].push == Push::Disconnected && !h.entries[1].h4_valid);
	CHECK(h.entries[2].push == Push::Rejected && h.entries[2].h4_valid);
	CHECK(h.accepted == 32 && h.disconnected == 1 && h.rejected == 1 && m.pushes == 34);
	CHECK(!h.mismatch34 && h.overwritten == 3);
}

TEST(sx_packet_rssi, "UNIT-RSSI-001", "SX126x reads both RSSIs and signed SNR from a single status")
{
	Chip chip{};
	int16_t rssi;
	int8_t snr;
	CHECK(sxStatus(&chip, &rssi, &snr) == 0);
	CHECK(chip.reads == 1 && rssi == -106 && chip.last_signal_rssi == -116);
	CHECK(chip.last_snr_x4 == -41);
	chip.error = -EIO;
	CHECK(sxStatus(&chip, &rssi, &snr) == -EIO);
}

TEST(rssi_selection, "UNIT-RSSI-002", "Live local CLI selection uses the matching queued packet")
{
	NodePrefs prefs{};
	CommonCLI cli{&prefs};
	LoRaRadio radio;
	radio._prefs = &prefs;
	char reply[100];
	uint8_t byte;
	CHECK(cli.handleRssiCmd(0, "get radio.rssi", reply) && !strcmp(reply, "> packet"));
	CHECK(radio.recvRaw(&byte, 1) == 1 && byte == 1);
	CHECK(radio._last_rssi == -106 && radio._last_snr == -10);
	CHECK(cli.handleRssiCmd(0, "set radio.rssi signal", reply) && !strcmp(reply, "OK"));
	CHECK(cli.handleRssiCmd(0, "get radio.rssi", reply) && !strcmp(reply, "> signal"));
	CHECK(radio.recvRaw(&byte, 1) == 1 && byte == 2);
	CHECK(radio._last_rssi == -108 && radio._last_snr == -2);
	CHECK(cli.handleRssiCmd(0, "set radio.rssi signal", reply) && cli.writes == 1);
	CHECK(cli.handleRssiCmd(0, "set radio.rssi packet", reply) && cli.writes == 2);
	CHECK(prefs.signal_rssi == 0 && radio._last_rssi == -108);
}

TEST(rssi_reject, "UNIT-RSSI-003", "Invalid, remote and unsupported selections leave preferences alone")
{
	NodePrefs prefs{};
	CommonCLI cli{&prefs};
	char reply[100];
	CHECK(!cli.handleRssiCmd(1, "set radio.rssi signal", reply));
	CHECK(!cli.handleRssiCmd(0, "get radio.rxgain", reply));
	for (auto bad : {"set radio.rssi", "set radio.rssi SIGNAL", "set radio.rssi signal extra"}) {
		CHECK(cli.handleRssiCmd(0, bad, reply) && !strncmp(reply, "Usage:", 6));
	}
	mesh::kLoRaRadioOps.last_signal_rssi = false;
	CHECK(cli.handleRssiCmd(0, "set radio.rssi signal", reply) && !strcmp(reply, "Error: unsupported"));
	CHECK(!prefs.signal_rssi && !cli.writes);
	prefs.signal_rssi = 1;
	LoRaRadio radio;
	radio._prefs = &prefs;
	radio._ops.last_signal_rssi = nullptr;
	uint8_t byte;
	CHECK(radio.recvRaw(&byte, 1) == 1 && radio._last_rssi == -106);
	mesh::kLoRaRadioOps.last_signal_rssi = true;
}
} // namespace
