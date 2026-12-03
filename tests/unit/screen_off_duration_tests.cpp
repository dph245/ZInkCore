#include "test.h"
#include "../../zephcore/helpers/ui-button/screen_off_duration.h"

TEST(screen_off_cycle, "UNIT-SCREEN-OFF-001", "Backlight choices advance and wrap") {
	CHECK(ui_screen_off_next(0) == 5);
	CHECK(ui_screen_off_next(5) == 10);
	CHECK(ui_screen_off_next(10) == 20);
	CHECK(ui_screen_off_next(20) == 30);
	CHECK(ui_screen_off_next(30) == 60);
	CHECK(ui_screen_off_next(60) == 120);
	CHECK(ui_screen_off_next(120) == 300);
	CHECK(ui_screen_off_next(300) == 5);
	CHECK(ui_screen_off_next(17) == 20);
}
