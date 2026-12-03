# ZInkCore 0.2.4

## Messages

The direct-message alert plays three groups of four short beeps, like a pager.
The existing message alert and buzzer settings control the sound.

On ThinkNode M1 Companion, a new direct message immediately opens its
first screen in the on-device reader, including while the app is connected.
With the frontlight off, the first Action press lights the current page and
leaves the message open. Press Action again to continue reading or select
`Done`. Messages remain available for app sync.

## Display and controls

The ThinkNode M1 Companion Status page shows the firmware version and
UTC build date. The clock spells out App, GPS and Local when space permits
and uses A, G and L on narrower displays.

On button UI companions with a controllable backlight, the new `Light time` page sets
the display light duration to 5, 10, 20, 30, 60, 120 or 300 seconds. The
choice takes effect immediately and survives a restart.

On ThinkNode M1, holding the Page button for one second keeps the frontlight
on. Holding it again turns the light off. With sound enabled, a short tone
confirms each toggle. This temporary choice resets at restart.

## Build fix

The ThinkNode M1 Repeater builds with the new display controls. The
Companion's `Light time` action is compiled only where it can be used.
