#!/usr/bin/env bash
# Run from the repository root in a clean release checkout.
set -euo pipefail

grep -Fxq 'set(ZEPHCORE_FIRMWARE_VERSION "0.2.8-zinkcore")' zephcore/CMakeLists.txt
notes=releasenotes/RELEASE_NOTES_0.2.8-zinkcore.md
grep -Fq 'Vor dem Update unbedingt alle Daten sichern' "$notes"
grep -Fq 'Back up all data before updating' "$notes"

out=release-028
files=(LICENSES.txt)
case "${1:-}" in
	build)
		mkdir "$out"
		python3 zephcore/scripts/board_manifest.py check
		rows=$(python3 zephcore/scripts/board_manifest.py matrix nrf companions)
		for license in LICENSE zephcore/helpers/ui/*.LICENSE; do
			printf '\n==== %s ====\n' "$license"
			cat "$license"
		done > "$out/LICENSES.txt"
		;;
	verify) ;;
	*) exit 2 ;;
esac

for board in thinknode_m1 t1000_e; do
	case "$board" in
		thinknode_m1) label=M1 ;;
		t1000_e) label=T1000-E ;;
	esac
	stem="ZInkCore-0.2.8-$label-MeshCore-Companion"
	files+=("$stem.uf2" "$stem-BLE-OTA.zip")
	if [[ $1 == build ]]; then
		# Only the unmodified default Companion row is eligible.
		grep -Fxq "$board|companion|||$board|||" <<< "$rows"
		west build -b "$board" zephcore --pristine
		for setting in CONFIG_ZEPHCORE_ROLE_COMPANION=y CONFIG_ZEPHCORE_BLE_DFU=y \
			'# CONFIG_ZEPHCORE_AX25 is not set' '# CONFIG_ZEPHCORE_ROLE_KISS_MODEM is not set' \
			'CONFIG_BT_DIS_FW_REV_STR="0.2.8-zinkcore"'; do
			grep -Fxq "$setting" build/zephyr/.config
		done
		cp build/zephyr/zephyr.uf2 "$out/$stem.uf2"
		cp build/zephyr/zephyr.zip "$out/$stem-BLE-OTA.zip"
	fi
done

cd "$out"
if [[ $1 == build ]]; then
	sha256sum "${files[@]}" > SHA256SUMS
fi
diff -u <(printf '%s\n' "${files[@]}" SHA256SUMS | sort) <(find . -mindepth 1 -printf '%P\n' | sort)
for file in "${files[@]}"; do
	test -s "$file"
done
sha256sum "${files[@]}" | diff -u SHA256SUMS -
