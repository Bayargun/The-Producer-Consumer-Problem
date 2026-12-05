# The Producer–Consumer Problem

**F.CSM302 Үйлдлийн систем · Бие даалт 1–2 · Сэдэв 12** · Эцсийн хувилбар: `v2.0`
**Баг:** IV-2-12
**Гишүүд:** B222270085, B210910806, B231940071, B241940069, B242270012, B242270505

_Operating System Concepts_ (Silberschatz, Galvin, Gagne, 10th ed., 2018), Chapter 7, Programming Project 4-ийн хэрэгжүүлэлт: **хязгаарлагдмал буфер (bounded buffer)**-ийг семафор ба mutex-ээр синхрончилж, producer/consumer thread-үүдийн ажиллагааг бодит цагийн UI-аар харуулна.

## Зорилго

- Номын шаардлагыг бүрэн хэрэгжүүлэх: тойрог буфер, `empty`/`full` тоолох семафор, `mutex` lock, Pthreads, командын мөрийн 3 параметр.
- Буферийн хэмжээ, producer/consumer-ийн тоо ба **хурдыг** өөрчилж, буферийн төлөв ба **wait / produce / consume** үйл явцыг бодит C програмаас харуулах.
- Зөв ажиллагааг автомат шалгалт (FIFO, хэтрэлтгүй байдал) болон 27 туршилтаар нотлох.

## Quick Start

Linux (Ubuntu 22.04+ дээр туршсан):

```bash
sudo apt install build-essential python3 python3-tk   # нэг удаа
git clone https://github.com/Bayargun/The-Producer-Consumer-Problem.git
cd The-Producer-Consumer-Problem
make            # ./pc үүснэ
make run        # номын жишээ: ./pc 10 2 3
make ui         # график UI
make test       # бүх туршилт (~1 мин) → tests/results.md-г дарж бичнэ
make tsan       # ThreadSanitizer шалгалт
```

Дэлгэцгүй орчинд (SSH, cloud VM): `sudo apt install xvfb && xvfb-run -a python3 src/gui.py`. Бүх командын жагсаалт: [docs/Manual.md](docs/Manual.md).

## Хэрэглээ

```
./pc [-j] <sleep_sec> <producers> <consumers> [buffer_size] [prod_ms] [cons_ms]
```

| Параметр             | Утга                                    | Муж      | Анхдагч |
| -------------------- | --------------------------------------- | -------- | ------- |
| `sleep_sec`          | `main` хэдэн секунд унтаад дуусах       | 1..3600  | —       |
| `producers`          | producer thread-ийн тоо                 | 1..32    | —       |
| `consumers`          | consumer thread-ийн тоо                 | 1..32    | —       |
| `buffer_size`        | буферийн нүдний тоо                     | 1..64    | 5       |
| `prod_ms`, `cons_ms` | санамсаргүй sleep-ийн дээд хязгаар (мс) | 0..10000 | 1000    |
| `-j`                 | үйлдэл бүрийг JSON мөрөөр гаргах (UI-д) |          |         |

Эхний 3 параметр номын шаардлага, үлдсэн нь даалгаврын нэмэлт. Дэлгэрэнгүйг [docs/Manual.md](docs/Manual.md)-ээс үзнэ үү.

## БД2: шүүмжийн дагуу хийсэн сайжруулалт

II-4-5 багийн харилцан шүүмжид (3 чухал, 7 бага, 3 санал) үндэслэн:

| # | Асуудал | Засвар | Нотолгоо |
|---|---|---|---|
| 1 | Семафорын самбар тооцоолсон утга харуулдаг | C програм `sem_getvalue`-ийн бодит утгыг event-д нэмж, UI нь `empty`, `full`, "замд" нүдийг харуулна | `check_log.py` I5, тест E1 |
| 2 | Хурдан горимд UI-ийн санах ой хязгааргүй өсдөг | Хязгааргүй queue-г арилгаж, reader thread шууд загварт хэрэглэнэ; лог 200 000 мөрөөр хязгаартай | 1 нүд, 8P+8C, 0 мс: 33 сек-д 480 MB → 60 сек-д 55 MB |
| 3 | Manual-д командууд дутуу | Manual-д бүх команд, `-j` дараалал, stdin, xvfb, WSL, `make test`-ийн хугацааг нэмсэн | docs/Manual.md |
| 4 | Ажиллаж байхад preset сонгогддог | Ажиллаж байхад жагсаалт түгжигдэнэ | UI |
| 5 | График хурдан хэлбэлзлийг алддаг | 20 мс тутмын min/max-ийг зурна | UI |
| 6 | Текст горимд хэвлэх дараалал зөрдөг | Мөрийг mutex дотор хэвлэнэ | тест E2: 34% → 0% |
| 7 | v1.0 tag эхний commit-ыг заадаг | Эцсийн commit-д `v2.0` tag | `git tag` |
| 8–9 | Баримт бичиг, тоо зөрдөг | Нэг хувилбар, тоог `tests/results.md`-ээс авсан | Final Report |
| 10 | stdin шалгалт сул | `200abc`, муж хэтэрсэн, хэт урт мөрийг татгалзана | тест E3 |
| 12–13 | Тест, кодын жижиг сайжруулалт | I6 шалгалт, 4P+4C unit тест, EINTR, нөөц цэвэрлэх, GitHub Actions CI | тест E4, `make tsan` |

Нийт: unit 4/4, тохиолдол **31/31 PASS**, ThreadSanitizer алдаагүй.

## Бүтэц

```
src/
  buffer.h, buffer.c   тойрог буфер, insert_item/remove_item (sem_wait → mutex → sem_post)
  main.c               аргумент шалгах, thread үүсгэх, sleep, JSON event, stdin команд
  gui.py               Tkinter UI: ./pc -j-ийг ажиллуулж, event-үүдийг дүрсэлнэ
tests/
  test_buffer.c        unit тест (FIFO, буруу хэмжээ, 4P+4C)
  check_log.py         JSON лог дээр I1–I6 нөхцлийг шалгагч
  cases.csv            31 туршилтын тохиолдол (өгөгдөл)
  run_tests.py         бүгдийг ажиллуулж tests/results.md гаргана
  results.md, logs/    сүүлийн ажиллагааны үр дүн ба лог
docs/
  Manual.md            суулгах, ажиллуулах, UI, алдааны заавар
  images/              screenshot-ууд
Makefile
.github/workflows/ci.yml   commit бүр дээр make test + make tsan
```

## Туршилтын үр дүн (товч)

31/31 тохиолдол PASS (БД2-т 4 регресс тест нэмсэн). Үүнд 14 буруу оролт, номын жишээ, захын утга (1 ба 64 нүд, 32+32 thread, 0 мс), стресс (секундэд 100 мянга+ event), хөгжүүлэлтийн явцад олдож засагдсан 2 синхрончлолын алдааны регресс тест орсон. Бүтэн хүснэгт: [tests/results.md](tests/results.md).

## Ашигласан сан, хэрэгсэл, AI

- C11, POSIX Threads (`pthread`), POSIX unnamed semaphore (`semaphore.h`), `stdatomic.h`. Гадны C сан ашиглаагүй.
- Python 3 стандарт сан: `tkinter`, `subprocess`, `json`. Гадны Python сан ашиглаагүй.
- **AI ашиглалт:** Anthropic-ийн **Claude** (claude.ai) AI туслахыг алхам алхмаар заах, кодын эхний хувилбарыг бичих, туршилт зохиоход ашигласан. БД2-т шүүмжийн засвар, тест, баримт бичгийн ноорог гаргахад мөн Claude ашигласан. Багийн гишүүд код бүрийг өөрсдийн компьютер дээр хөрвүүлж, ажиллуулж, screenshot-оор шалгаж, туршилтын үр дүнг гараар тулгасан. Дэлгэрэнгүйг тайлангийн "Хэрэгжилт" хэсэгт тусгасан.

## Ашигласан материал

- A. Silberschatz, P. B. Galvin, G. Gagne. _Operating System Concepts_, 10th ed., Wiley, 2018. §4.4.1 (Pthreads), §7.1.1 (Bounded-Buffer), §7.3 (POSIX Synchronization), Chapter 7 Programming Project 4.
- Linux man-pages: `sem_init(3)`, `sem_wait(3)`, `sem_trywait(3)`, `pthread_create(3)`, `pthread_mutex_lock(3p)`, `flockfile(3)`, `rand_r(3)`, `_exit(2)`.
- Python documentation: `tkinter`, `subprocess`.
