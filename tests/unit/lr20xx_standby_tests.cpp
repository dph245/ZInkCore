#include "test.h"

namespace {
enum lr20xx_status_t { LR20XX_STATUS_OK, LR20XX_STATUS_ERROR };
constexpr int LR20XX_SYSTEM_STANDBY_MODE_RC = 0, LR20XX_SYSTEM_CHIP_MODE_STBY_RC = 2;
struct lr20xx_system_stat2_t { int chip_mode; };
struct lr20xx_data { int hal_ctx; };
int attempts, losses;
lr20xx_status_t lr20xx_system_set_standby_mode(void *, int mode)
{
	CHECK(mode == LR20XX_SYSTEM_STANDBY_MODE_RC);
	attempts++;
	return LR20XX_STATUS_OK;
}
lr20xx_status_t lr20xx_system_get_status(void *, void *, lr20xx_system_stat2_t *s, void *)
{
	s->chip_mode = attempts <= losses ? 5 : LR20XX_SYSTEM_CHIP_MODE_STBY_RC;
	return LR20XX_STATUS_OK;
}
#include "lr20xx_standby.inc"
} // namespace

TEST(lr20xx_stop, "UNIT-LR20XX-001", "Only confirmed standby succeeds within two attempts")
{
	lr20xx_data data{};
	for (losses = 0; losses <= 2; losses++) {
		attempts = 0;
		CHECK(lr20xx_standby(&data) == (losses == 2 ? LR20XX_STATUS_ERROR : LR20XX_STATUS_OK));
		CHECK(attempts == (losses == 0 ? 1 : 2));
	}
}
