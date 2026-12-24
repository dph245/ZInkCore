#include "test.h"
#include "NodePrefs.h"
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

struct Ops { bool last_signal_rssi; };
namespace mesh {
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
		uint8_t data[1];
		uint16_t len;
		int16_t rssi;
		int8_t snr_x4, signal_rssi;
	};
	static constexpr int RX_RING_SIZE = 3;
	RxPacket _rx_ring[3] = {{{1}, 1, -106, -40, -116}, {{2}, 1, -106, -8, -108}, {}};
	int _rx_head = 2, _rx_tail = 0;
	float _last_rssi = 0, _last_snr = 0;
	Ops _ops{true};
	NodePrefs *_prefs = nullptr;
	void printRxEnds() {}
	int recvRaw(uint8_t *, int);
};

#include "packet_rssi.inc"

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
	radio._ops.last_signal_rssi = false;
	uint8_t byte;
	CHECK(radio.recvRaw(&byte, 1) == 1 && radio._last_rssi == -106);
	mesh::kLoRaRadioOps.last_signal_rssi = true;
}
} // namespace
