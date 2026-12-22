set -e
export PATH=$HOME/.devkitsms/bin:$PATH; D=$HOME/.devkitsms; mkdir -p obj
CF="-mz80 -I$D/include --peep-file $D/include/peep-rules.txt"
sdcc -c $CF --max-allocs-per-node ${OPT:-8000} src/main.c -o obj/main.rel
sdcc -c $CF src/vid.c -o obj/vid.rel
sdcc -c $CF gen/tables.c -o obj/tables.rel
sdcc -Wl-u -o obj/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $D/lib/crt0_sms.rel obj/main.rel obj/vid.rel obj/tables.rel $D/lib/SMSlib.lib $D/lib/PSGlib.lib >/dev/null 2>&1 || true
rm -f obj/game.ihx
sdcc -o obj/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $D/lib/crt0_sms.rel obj/main.rel obj/vid.rel obj/tables.rel $D/lib/SMSlib.lib $D/lib/PSGlib.lib
ihx2sms obj/game.ihx obj/code.sms
python3 mkrom.py obj/code.sms gen/data.bin CinderKite.sms
grep -E "_CODE|_DATA|_INITIALIZED" obj/game.map | head -4
