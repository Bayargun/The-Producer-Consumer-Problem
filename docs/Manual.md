# Хэрэглэгчийн гарын авлага (Manual)

Producer–Consumer Problem · F.CSM302 · Баг **IV-2-12** · Бие даалт 2 эцсийн хувилбар (`v2.0`)

Энэ гарын авлагыг дагаж, шинэ Linux компьютер дээр програмыг суулгах, ажиллуулах, UI ашиглах, туршилтыг дахин хийх боломжтой.

---

## 1. Шаардлагатай орчин

| Хэрэгсэл | Хувилбар | Шалгах команд |
|---|---|---|
| Linux (Ubuntu, Debian гэх мэт) | Ubuntu 22.04, 24.04 дээр туршсан | `cat /etc/os-release` |
| GCC (C11, pthread) | 11+ (13.3 дээр туршсан) | `gcc --version` |
| make | дурын | `make --version` |
| Python 3 | 3.10+ (3.12, 3.13 дээр туршсан) | `python3 --version` |
| Tkinter | Python-той тохирох (зөвхөн UI-д) | `python3 -c "import tkinter"` |
| Дэлгэц | зөвхөн UI-д: X server, WSLg эсвэл `xvfb-run` | `echo $DISPLAY` |

Суулгах (нэг удаа):

```bash
sudo apt update
sudo apt install build-essential python3 python3-tk git
```

> **Дэлгэцгүй орчин (SSH, cloud VM):** `sudo apt install -y xvfb`, дараа нь `xvfb-run -a python3 src/gui.py`. Тест, командын мөрийн горимд дэлгэц хэрэггүй.
>
> **`python3-tk` суухгүй бол:** систем дээр Tk-тэй өөр Python байгаа эсэхийг шалгана (`python3.12 -c "import tkinter"`), байвал `make ui PYTHON=python3.12` гэж ажиллуулна.
>
> **Windows:** Windows 11-ийн WSL2 (WSLg) дээр UI шууд ажиллана. Windows 10-ийн WSL-д X server (жишээ нь VcXsrv) суулгаж `export DISPLAY=:0` тохируулна.
>
> **macOS/Windows:** Програм Linux-ийн POSIX unnamed semaphore (`sem_init`)-ийг ашигладаг. macOS дээр `sem_init` дэмжигддэггүй тул ажиллахгүй. Windows дээр **WSL (Ubuntu)** суулгаж ашиглана уу.

## 2. Татах ба хөрвүүлэх

```bash
git clone https://github.com/Bayargun/The-Producer-Consumer-Problem.git
cd The-Producer-Consumer-Problem
make
```

Амжилттай бол төслийн хавтсанд `pc` гэсэн програм үүснэ. `make` байхгүй бол:

```bash
gcc -Wall -pthread src/buffer.c src/main.c -o pc
```

`make` нь `-Wall -Wextra -O2`-оор хөрвүүлнэ. Хатуу горим (`-Wpedantic -Werror`, тест ашигладаг): `make strict`.

Бүх make команд:

| Команд | Юу хийх | Хугацаа |
|---|---|---|
| `make` | `./pc` үүсгэнэ | ~1 сек |
| `make strict` | `-Wpedantic -Werror`-той хөрвүүлнэ | ~1 сек |
| `make run` | номын жишээ `./pc 10 2 3` | 10 сек |
| `make unit` | unit тест (1, 5, 64 нүд + 4P/4C) | ~1 сек |
| `make test` | unit + 31 тохиолдол. **`tests/results.md`, `tests/logs/`-ийг дарж бичнэ** | ~1 мин |
| `make tsan` | ThreadSanitizer-тэй ажиллуулж data race шалгана | ~10 сек |
| `make ui` | UI (дэлгэц шаардлагатай) | — |
| `make clean` | хөрвүүлсэн файлуудыг устгана | — |

## 3. Командын мөрөөс ажиллуулах (номын шаардлага)

```
./pc <sleep_sec> <producers> <consumers> [buffer_size] [prod_ms] [cons_ms]
```

Жишээ:

```bash
./pc 10 2 3                # номын жишээ: 10 сек, 2 producer, 3 consumer, 5 нүд
./pc 10 3 1 5 100 1000     # producer хурдан → буфер дүүрнэ
./pc 10 1 3 5 1000 100     # consumer хурдан → буфер хоосорно
```

Параметрийн муж: `sleep_sec` 1..3600, `producers`/`consumers` 1..32, `buffer_size` 1..64, `prod_ms`/`cons_ms` **0..10000** мс. (UI-ийн хурдны слайдер 0..3000 мс-ээр хязгаарлагдана; түүнээс удааныг командын мөрөөс өгнө.)

Гаралт:

```
Тохиргоо: sleep=10s producers=2 consumers=3 buffer=5 prod_ms=1000 cons_ms=1000
producer 2 produced 276671478
consumer 2 consumed 276671478
...
Дүн: produced=21 consumed=21 buffer-д үлдсэн~0
```

`main` нь `sleep_sec` секунд унтаад програмыг дуусгана (номын Figure 7.15).

`produced`/`consumed` мөрийг buffer-ийн mutex **дотор** хэвлэдэг тул `consumed X` мөр хэзээ ч `produced X`-ээс өмнө гарахгүй (БД2 засвар).

### JSON горим ба терминалаас шалгах

`-j` нь **заавал эхний** аргумент байна:

```bash
./pc -j 10 2 3 5 500 500                          # JSON мөрүүд
./pc -j 3 2 3 5 500 500 | python3 tests/check_log.py   # I1–I6 шалгалт → PASS/FAIL
./pc -j 3 2 3 5 500 500 > run.jsonl               # файлд хадгалах
```

Ажиллаж байх үед stdin-ээр хурд солих (UI яг ингэж ажилладаг):

```bash
(sleep 1; echo "prod_ms 200"; sleep 1; echo "cons_ms 100"; sleep 1) \
  | ./pc -j 4 1 1 3 800 800 | grep -E '"speed"|"error"'
```

Команд нь яг `prod_ms N` эсвэл `cons_ms N` (N = 0..10000 бүхэл тоо). `prod_ms 200abc`, `prod_ms 10001`, 127-оос урт мөр зэрэгт `{"ev":"error"}` буцаана.

### Алдааны мессежүүд

| Оролт | Мессеж |
|---|---|
| `./pc` | `Хэрэглээ: pc [-j] <sleep_sec> ...` |
| `./pc abc 2 3` | `Алдаа: sleep_sec = "abc" бүхэл тоо биш байна.` |
| `./pc 10 0 3` | `Алдаа: producers = 0, зөвшөөрөгдөх муж [1..32].` |
| `./pc 10 2 3 100` | `Алдаа: buffer_size = 100, зөвшөөрөгдөх муж [1..64].` |

Алдаатай үед програм exit code **1** буцаана.

## 4. UI ашиглах

```bash
make ui          # эсвэл: python3 src/gui.py
```

![UI ерөнхий харагдах байдал (v2.0, номын жишээ)](images/bd2-book.png)

![Producer давамгай: буфер дүүрч, семафорын самбар бодит утга харуулна](images/bd2-producer.png)

### 4.1 Тохиргоо (зүүн хэсэг)

| Талбар | Тайлбар |
|---|---|
| Бэлэн хувилбар | 6 бэлэн сценари: номын жишээ, тэнцүү хурд, producer давамгай, consumer давамгай, 1 нүд, 16 нүд |
| Буферийн хэмжээ, Producer тоо, Consumer тоо, Хугацаа | Утгыг шууд бичих эсвэл сумаар өөрчилнө. Муж нь хажууд нь бичигдсэн |
| Producer / Consumer хурд | Санамсаргүй sleep-ийн дээд хязгаар. **Ажиллаж байхад ч** өөрчилж болно. Програм руу шууд илгээгдэнэ |

Товчнууд:
- **▶ Эхлүүлэх**: оролтыг шалгаад `./pc -j ...`-г ажиллуулна.
- **■ Зогсоох**: ажиллаж буй програмыг зогсооно.
- **↺ Reset**: зогсоож, бүх тохиргоог анхны утгад нь буцаана.
- **Лог хадгалах**: ажиллагааны event-ийг `.jsonl` файлд хадгална. Санах ойг хамгаалах үүднээс **эхний 200 000 мөр** хүртэл хадгална (0 мс хурдад ~2 сек). Бүтэн лог хэрэгтэй бол терминалаас `./pc -j ... > run.jsonl` ажиллуулна.
- **Зөв эсэхийг шалгах**: `tests/check_log.py`-г хадгалсан лог дээр ажиллуулж PASS/FAIL харуулна.
- Ажиллаж байх үед тоон талбар болон **бэлэн хувилбарын жагсаалт түгжигдэнэ**. Шинэ тохиргоо сонгохдоо эхлээд ■ Зогсоох дарна.

### 4.2 Дүрслэл (баруун хэсэг)

| Хэсэг | Юу харуулах вэ |
|---|---|
| Producer / Consumer thread-үүд | Thread бүр нэг хайрцаг. **Цагаан** = sleep, **ногоон/улбар** = яг одоо produce/consume хийлээ, **улаан** = `sem_wait` дээр **хүлээж** байна, **цэнхэр хүрээ** = сая сэрлээ. Доор нь хийсэн үйлдлийн тоо |
| Тойрог буфер | Нүд бүр: индекс, утга (сүүлийн 4 орон), хийсэн producer. Ногоон = дүүрсэн, саарал = хоосон. `▲in` = дараагийн бичих, `▲out` = дараагийн унших байрлал |
| Синхрончлолын объектууд | C програмын `sem_getvalue`-ээр авсан **бодит** `empty`, `full` утга. **замд** = `sem_wait`-ийг давсан ч `sem_post` хараахан хийгээгүй нүд. Иймд `empty + full ≤ size` (тэнцүү биш!). Жишээ: ердийн хурдад event-ийг хэвлэж буй thread өөрөө "замд" байгаа тул ихэвчлэн `empty + full = size − 1`; 8P+8C, 0 мс үед 0–4 хооронд хэлбэлзэнэ |
| Буферийн дүүргэлт | Сүүлийн 20 секундын дүүргэлтийн график. 20 мс тутмын **хамгийн бага/их** утгыг босоо зураасаар харуулна. Улаан тасархай шугам = дүүрэн |
| Блоклогдсон (wait) | Thread `sem_wait` дээр үнэхээр блоклогдсон (`sem_trywait` амжилтгүй болсон) тоо |
| Event лог | C програмаас ирсэн event бүр: `P2 → нүд[3]` (produce), `C1 ← нүд[0]` (consume), `ХҮЛЭЭЖ байна`, `сэрлээ` |

### 4.3 Санал болгох туршилтууд

1. **Номын жишээ** → consumer-ууд ихэвчлэн улаан (буфер хоосон).
2. **Producer давамгай** → буфер 5/5 дүүрч, бүх producer улаан. Дараа нь Consumer хурдыг 50 болгож буфер хоосорч эхлэхийг ажиглана.
3. **1 нүдтэй буфер** → график 0 ↔ 1 хооронд үсэрнэ (P, C заавал ээлжилнэ).
4. Буферийн хэмжээнд `0` бичээд ▶ → алдааны мессеж.

### 4.4 Тоогоор шалгах арга

Дэлгэц дээрх дараах тэгшитгэлүүд үргэлж биелэх ёстой:

- `дүүрсэн нүд = Produced − Consumed`
- `in = Produced mod size`, `out = Consumed mod size`
- Producer-уудын тоолуурын нийлбэр = Produced, consumer-уудынх = Consumed

## 5. Туршилтыг дахин хийх

```bash
make test        # эсвэл: python3 tests/run_tests.py
```

1. Кодыг `-Wall -Wextra -Wpedantic -Werror`-той хөрвүүлнэ.
2. Unit тест (`tests/test_buffer.c`) ажиллуулна.
3. `tests/cases.csv`-ийн 31 тохиолдлыг ажиллуулна (~1 минут).
4. Үр дүнг `tests/results.md` хүснэгт, лог-ийг `tests/logs/<ID>.jsonl.gz` болгож хадгална. **Өмнөх үр дүнг дарж бичнэ.** Том логийн эхний 20 000 мөрийг л хадгална (GitHub-ийн хэмжээ); шалгалтыг бүтэн лог дээр хийдэг.

`check_log.py`-ийн нөхцлүүд: I1 `0 ≤ count ≤ size`, I2 дүүрсэн нүд = count, I3 FIFO, I4 slot-д зөв item, I5 семафорын бодит утга (`full ≤ count`, `empty ≤ size − count`), I6 `in`/`out` заагч ба буферийн бүх нүд. Тестийн бүлгүүд: A буруу оролт, B үндсэн, C захын утга, D стресс/регресс, E БД2 шүүмжийн регресс.

ThreadSanitizer: `make tsan`. GitHub дээр commit бүрт `.github/workflows/ci.yml` автоматаар `make strict`, `make test`, `make tsan` ажиллуулна.

Зөвхөн зарим тохиолдол: `python3 tests/run_tests.py B1 C3`

Лог-ийг дахин шалгах: `zcat tests/logs/B1.jsonl.gz | python3 tests/check_log.py`

Шинэ туршилт нэмэх: `tests/cases.csv`-д мөр нэмнэ (файлын эхэнд формат тайлбарласан).

```
E1;Миний туршилт;10 нүд, 5P 5C;3 5 5 10 50 50;pass
```

## 6. JSON event протокол (`./pc -j`)

UI ба тест энэ протоколоор C програмтай харилцана. stdout-д мөр бүр нэг JSON:

| `ev` | Талбарууд | Утга |
|---|---|---|
| `config` | `sleep, producers, consumers, size, prod_ms, cons_ms` | эхлэх тохиргоо |
| `produce` / `consume` | `who, item, slot, count, in, out, empty, full, buf[]` | mutex **дотор** хэвлэгдэнэ → буферийн бодит төлөв. `empty`, `full` = `sem_getvalue` |
| `wait` | `who, reason` (`full` / `empty`) | thread семафор дээр блоклогдлоо |
| `wake` | `who, reason` | блоклогдсон thread сэрлээ |
| `speed` | `prod_ms, cons_ms` | хурд өөрчлөгдлөө |
| `error` | `msg` | буруу stdin команд |
| `end` | `produced, consumed` | `main` унтаж дуусаад гарах үед |

stdin команд (мөр тутам): `prod_ms <0..10000>`, `cons_ms <0..10000>`.

Бүх event-д `t` = програм эхэлснээс хойших миллисекунд.

## 7. Түгээмэл асуудал

| Асуудал | Шийдэл |
|---|---|
| `gcc: command not found` | `sudo apt install build-essential` |
| `No module named 'tkinter'` | `sudo apt install python3-tk` |
| UI: "C програм олдсонгүй" | Төслийн хавтсанд `make` ажиллуулна. Эсвэл `python3 src/gui.py --bin /зам/pc` |
| `expected declaration or statement at end of input` | Файл дутуу хуулагдсан. Copy-paste хийхийн оронд repo-оос `git clone` хийнэ |
| `./pc: No such file or directory` | Хөрвүүлэлт амжилтгүй болсон. Дээрх алдааг уншина |
| 0 мс хурдтай UI удаашрах | Секундэд 100 мянга+ event гардаг. UI сүүлийн төлөвийг 25 удаа/сек зурж, лог цонхонд сүүлийн 120 event-ийг харуулна. Python гүйцэхгүй бол C програм stdout дээр түр хүлээдэг тул санах ой өсөхгүй (~55 MB) |
| `make ui`: `couldn't connect to display` | Дэлгэц алга. `xvfb-run -a python3 src/gui.py` эсвэл WSLg/X server ашиглана |
| `make test` удаан | Ердийн: ~1 минут. Зөвхөн заримыг: `python3 tests/run_tests.py E1 E2` |
| macOS дээр семафор ажиллахгүй | 1-р хэсгийн тэмдэглэлийг үзнэ үү (WSL эсвэл Linux) |
