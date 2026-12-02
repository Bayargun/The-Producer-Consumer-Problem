# Producer-Consumer (OSC Project 4) - Makefile
#   make          C програмыг хөрвүүлнэ (./pc)
#   make strict   -Wpedantic -Werror-той хөрвүүлнэ (тест үүнийг ашигладаг)
#   make unit     зөвхөн unit тест (tests/test_buffer.c)
#   make test     бүх туршилт (unit + tests/cases.csv, ~1.5 мин) → tests/results.md
#                 АНХААР: tests/results.md, tests/logs/-ийг дарж бичнэ
#   make tsan     ThreadSanitizer-тэй хөрвүүлж 5 сек ачаалалтай ажиллуулна
#   make ui       Tkinter UI (дэлгэц шаардлагатай: DISPLAY / WSLg / xvfb-run)
#   make run      номын жишээ: ./pc 10 2 3
#   make clean    хөрвүүлсэн файлуудыг устгана

CC      = gcc
CFLAGS  ?= -Wall -Wextra -O2
STRICT   = -Wall -Wextra -Wpedantic -Werror -O2
LDFLAGS += -pthread
PYTHON  ?= python3

SRC = src/buffer.c src/main.c
HDR = src/buffer.h

.PHONY: all strict test unit ui run tsan clean

all: pc

pc: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS)

strict:
	$(CC) $(STRICT) $(SRC) -o pc $(LDFLAGS)

tests/test_buffer: src/buffer.c tests/test_buffer.c $(HDR)
	$(CC) $(CFLAGS) src/buffer.c tests/test_buffer.c -o $@ $(LDFLAGS)

unit: tests/test_buffer
	./tests/test_buffer

test: pc
	$(PYTHON) tests/run_tests.py

tsan: $(SRC) $(HDR)
	$(CC) -fsanitize=thread -g -O1 $(SRC) -o pc_tsan $(LDFLAGS)
	@# _exit() нь TSan-ий exit code-ийг алгасдаг тул stderr-ийг шууд шалгана
	./pc_tsan -j 5 8 8 2 0 0 > /dev/null 2> tsan.log; \
	if grep -q "WARNING: ThreadSanitizer" tsan.log; then cat tsan.log; exit 1; \
	else echo "TSan: data race олдсонгүй"; rm -f tsan.log; fi

ui: pc
	$(PYTHON) src/gui.py

run: pc
	./pc 10 2 3

clean:
	rm -f pc pc_tsan tests/test_buffer
	rm -rf src/__pycache__ tests/__pycache__
