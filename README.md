# Управління подіями та реєстрацією учасників

Екзаменаційний проєкт з C++20, **варіант 18**.

## 1. Назва та призначення

Консольна система для організації заходів і реєстрації учасників. Вона дає змогу:

- створювати події та керувати їхнім життєвим циклом (чернетка → реєстрація → проведення → завершення / скасування);
- реєструвати учасників і контролювати кількість вільних місць;
- розраховувати вартість участі за однією з трьох стратегій;
- скасовувати подію разом з усіма реєстраціями в одній транзакції;
- формувати аналітичні звіти.

Технології: **C++20** (`std::ranges`, `std::optional`, `std::chrono`), **CMake**, **SQLite** (файлова БД, сервер не потрібен), **sqlite_orm**, **GoogleTest**, **Git**.

## 2. Структура проєкту

```
├── CMakeLists.txt              кореневий файл збирання (C++20, прапорці компілятора)
├── cmake/Dependencies.cmake    завантаження SQLite, sqlite_orm, GoogleTest (FetchContent)
├── scripts/build.bat           збирання + запуск тестів однією командою (Windows)
├── include/eventmgr/           ПУБЛІЧНИЙ інтерфейс бібліотек
│   ├── common/                 Exceptions.h (ієрархія виключень), DateUtils.h
│   ├── model/                  Event.h, Registration.h, Enums.h (статуси, категорії)
│   ├── db/                     Database.h, IEventRepository.h, IRegistrationRepository.h,
│   │                           SqliteRepositories.h
│   ├── pricing/                PricingStrategies.h   (патерн Strategy)
│   ├── state/                  EventLifecycle.h      (патерн State)
│   ├── service/                EventService.h, RegistrationService.h (бізнес-правила)
│   └── report/                 ReportService.h       (звіти на std::ranges)
├── src/                        реалізації (.cpp), окремо від оголошень (.h)
│   ├── common/ model/
│   ├── db/                     StorageSchema.h — внутрішня схема ORM, Database, репозиторії
│   ├── pricing/ state/ service/ report/
│   └── CMakeLists.txt          статичні бібліотеки eventdb та eventcore
├── app/                        консольний застосунок event_manager
│   ├── main.cpp                розбір параметрів командного рядка
│   ├── ConsoleApp.*            меню, таблиці, демонстраційний сценарій
│   ├── ConsoleIO.*             введення/виведення UTF-8 (кирилиця в консолі Windows)
│   └── SampleData.*            демонстраційні дані (створюються через сервіси)
└── tests/                      тести GoogleTest (event_tests)
```

### Компоненти та залежності

```
event_manager (app) ──▶ eventcore (static) ──▶ eventdb (static) ──▶ sqlite_orm ──▶ SQLite
event_tests  (tests) ──▶ eventcore
```

| Компонент | Призначення |
|---|---|
| **eventdb** | Статична бібліотека роботи з БД: моделі, схема ORM, `Database` (підключення, транзакції), репозиторії, ієрархія виключень. Тип сховища sqlite_orm прихований за PIMPL (`Database::Impl`), тому публічні заголовки не містять ні ORM, ні SQL. |
| **eventcore** | Статична бібліотека бізнес-логіки: сервіси з бізнес-правилами, Strategy, State, звіти. Працює з даними **лише через інтерфейси** `IEventRepository` / `IRegistrationRepository`. |
| **event_manager** | Консольний застосунок; використовує тільки публічний API бібліотек, жодних SQL-запитів. |
| **event_tests** | 10 тестів GoogleTest на окремій тестовій БД. |

Основні класи:

- `Database` — відкриття файлу БД, `initSchema()` (синхронізація структури), `runInTransaction()` (BEGIN / COMMIT / ROLLBACK), слухач подій транзакції.
- `SqliteEventRepository`, `SqliteRegistrationRepository` — патерн **Repository**: додавання, отримання за ID (`std::optional`), колекція, вибірки за критеріями, оновлення, видалення. Помилки SQLite перетворюються на `StorageException`.
- `EventService` — створення подій, зміни стану, транзакційне скасування події.
- `RegistrationService` — реєстрація, підтвердження, скасування; три бізнес-правила; вартість через `PricingCalculator`.
- `IPricingStrategy` + `BasePricingStrategy`, `CategoryPricingStrategy`, `DynamicPricingStrategy`; контекст `PricingCalculator`.
- `EventState` + 6 класів станів; контекст `EventLifecycle`.
- `ReportService` — три звіти.

## 3. Структура бази даних

Файл SQLite (за замовчуванням `events.db`). Схему описано в `src/db/StorageSchema.h` через `sqlite_orm::make_storage`; таблиці створює `Database::initSchema()` (`sync_schema`).

### Таблиця `events` — подія (сутність `Event`)

| Стовпець | Тип | Обмеження | Опис |
|---|---|---|---|
| `id` | INTEGER | PRIMARY KEY AUTOINCREMENT | ідентифікатор |
| `title` | TEXT | NOT NULL | назва |
| `category` | TEXT | NOT NULL | категорія події (Конференція, Воркшоп, Мітап…) |
| `description` | TEXT | NOT NULL | опис |
| `event_date` | TEXT | NOT NULL | дата проведення, `РРРР-ММ-ДД` |
| `location` | TEXT | NOT NULL | місце проведення |
| `max_participants` | INTEGER | NOT NULL, `CHECK > 0` | максимальна кількість учасників |
| `price` | REAL | NOT NULL, `CHECK >= 0` | базова вартість участі, грн |
| `status` | TEXT | NOT NULL | стан: `Draft`, `RegistrationOpen`, `RegistrationClosed`, `InProgress`, `Completed`, `Cancelled` |

### Таблиця `registrations` — реєстрація (сутність `Registration`)

| Стовпець | Тип | Обмеження | Опис |
|---|---|---|---|
| `id` | INTEGER | PRIMARY KEY AUTOINCREMENT | ідентифікатор |
| `event_id` | INTEGER | NOT NULL, FOREIGN KEY → `events.id` ON DELETE CASCADE | подія |
| `participant_name` | TEXT | NOT NULL | ПІБ учасника |
| `contact` | TEXT | NOT NULL | контактні дані (e-mail / телефон, нормалізовані) |
| `registration_date` | TEXT | NOT NULL | дата реєстрації, `РРРР-ММ-ДД` |
| `status` | TEXT | NOT NULL | `Pending` (очікує), `Confirmed` (підтверджено), `Cancelled` (скасовано) |
| `participant_category` | TEXT | NOT NULL | `Regular`, `Student`, `Guest` |
| `paid_amount` | REAL | NOT NULL | розрахована стратегією вартість участі |

### Зв'язки

`events` **1 — N** `registrations`: одна подія має багато реєстрацій, кожна реєстрація належить одній події. Видалення події каскадно видаляє її реєстрації. Перевірку зовнішніх ключів увімкнено (`PRAGMA foreign_keys = ON`).

Дати зберігаються як TEXT у форматі ISO, тому їх можна коректно порівнювати як рядки (`BETWEEN`).

## 4. Основні функції та режими роботи

### Режими запуску

| Команда | Режим |
|---|---|
| `event_manager` | інтерактивне меню, БД `events.db` у поточному каталозі |
| `event_manager --db my.db` | меню з іншим файлом БД |
| `event_manager --seed` | меню; порожню БД буде заповнено демо-даними |
| `event_manager --demo` | покрокова демонстрація всіх вимог на тимчасовій БД у пам'яті |

### Меню

```
 1. Список подій                    8. Скасувати подію (транзакція)
 2. Створити подію                  9. Видалити подію
 3. Змінити стан події             10. Пошук подій за критеріями
 4. Зареєструвати учасника         11. Стратегія ціноутворення
 5. Підтвердити реєстрацію         12. Аналітичні звіти
 6. Скасувати реєстрацію           13. Заповнити демо-даними
 7. Реєстрації події               14. Демонстраційний сценарій
```

### Бізнес-правила (`RegistrationService`)

1. **Реєстрація можлива лише для події у стані відкритої реєстрації.** Перевіряє поточний об'єкт стану (`EventLifecycle::canRegister()`); інакше генерується `RegistrationNotOpenException`.
2. **Кількість підтверджених реєстрацій не може перевищувати місткість.** Перевіряється при негайному підтвердженні та при підтвердженні реєстрації зі статусом «Очікує»; інакше `CapacityExceededException`. Реєстрацію без підтвердження («лист очікування») можна підтвердити, коли звільниться місце.
3. **Один учасник не може мати декілька активних реєстрацій на одну подію.** Учасника визначає контакт, нормалізований до нижнього регістру й без пробілів по краях. Активна реєстрація — будь-яка, крім скасованої. Інакше `DuplicateRegistrationException`.

### Патерн Strategy — вартість участі

Усі стратегії реалізують `IPricingStrategy::calculate(const PricingContext&) -> double` і отримують однакові вхідні дані: тариф, категорію учасника, дату реєстрації та дату події. Стратегію можна змінити під час роботи (`RegistrationService::setPricingStrategy`, пункт меню 11), а код сервісу при цьому не змінюється.

| Стратегія | Алгоритм |
|---|---|
| **Базова** | встановлений тариф події без змін |
| **Категорійна** | множник за категорією учасника: студент 50%, звичайний 100%, запрошений гість безкоштовно |
| **Динамічна** | шкала за кількістю днів до події: ≥30 днів −25%, 14–29 −10%, 3–13 базова ціна, 0–2 +20% |

### Патерн State — життєвий цикл події

| Стан | Допустимі дії → новий стан |
|---|---|
| Draft (Чернетка) | Відкрити реєстрацію → RegistrationOpen; Скасувати → Cancelled |
| RegistrationOpen | Закрити реєстрацію → RegistrationClosed; Скасувати → Cancelled |
| RegistrationClosed | Відкрити повторно → RegistrationOpen; Розпочати → InProgress; Скасувати → Cancelled |
| InProgress (Триває) | Завершити → Completed |
| Completed, Cancelled | кінцеві стани, повторна активація неможлива |

Кожен стан — окремий клас, похідний від `EventState`. Базовий клас за замовчуванням відхиляє всі дії (`InvalidStateTransitionException`), а конкретний стан перевизначає лише дозволені.

### Транзакція: скасування події (`EventService::cancelEvent`)

В одній транзакції (`Database::runInTransaction`):
1. усі активні реєстрації події отримують статус «Скасовано» (рахується сума повернення);
2. подія переходить у стан «Скасовано» (перевірка State);
3. новий стан події зберігається.

- **COMMIT:** подія у стані, що дозволяє скасування, — усі зміни фіксуються.
- **ROLLBACK:** якщо подія вже триває або завершена, крок 2 генерує виключення *після* зміни реєстрацій. Тоді виконується ROLLBACK, і в БД не лишається жодної скасованої реєстрації. Тест перевіряє це через spy-репозиторій.

### Аналітичні звіти (`ReportService`, `std::ranges` + `std::optional`)

1. **Описова статистика:** загальна кількість подій; кількість подій за категоріями й станами; загальна кількість реєстрацій і підтверджених учасників; середня кількість учасників на подію; кількість реєстрацій за статусами; середня, мінімальна й максимальна вартість.
2. **Популярність і завантаженість:** топ-N подій за кількістю учасників; сортування за заповненістю; подія з найвищим попитом ((підтверджені + очікують) / місткість); події з попитом ≥ 80%; реєстрації, середня заповненість і дохід за категоріями подій; загальний і середній дохід.
3. **Додатковий — динаміка реєстрацій:** групування за місяцями (кількість, скасування, дохід), пікові місяці, частка скасувань, структура учасників за категоріями, середня кількість днів між реєстрацією та подією.

Використані засоби: `views::filter`, `views::transform`, `views::take`, `views::values`, `views::common`, `ranges::sort` з проєкціями, `ranges::count_if`, `ranges::max_element`, `ranges::min/max`, `ranges::find`, `ranges::for_each`. Значення, які можуть бути відсутні (середні, пікові значення, подія з найвищим попитом), повертаються як `std::optional`. Звіти лише читають дані через Repository.

### Ієрархія виключень (`include/eventmgr/common/Exceptions.h`)

```
AppException (std::runtime_error)
├── DomainException                    помилки предметної області
│   ├── ValidationException            некоректні дані
│   ├── EntityNotFoundException        сутність не знайдено
│   ├── BusinessRuleException          порушення правила (номер правила)
│   │   ├── RegistrationNotOpenException     правило 1
│   │   ├── CapacityExceededException        правило 2
│   │   └── DuplicateRegistrationException   правило 3
│   └── InvalidStateTransitionException      недопустимий перехід стану
└── StorageException                   помилки БД (CHECK, FOREIGN KEY, файл…)
    └── TransactionException           помилка транзакції
```

Консоль перехоплює виключення окремо за типами (`ConsoleApp::guarded`) і показує, що саме сталося: порушено бізнес-правило, перехід стану недопустимий, помилка в даних чи помилка зберігання. Аварійного завершення програми немає.

## 5. Приклади сценаріїв

Фрагменти виводу `event_manager --demo`:

```
══════ 3. Бізнес-правило 1 — реєстрація лише при відкритій реєстрації ══════
  ▸ Реєстрація на «Демо-воркшоп з SQLite» (стан «Чернетка»)
    ✗ [BusinessRuleException, правило №1] ... реєстрація на подію «Демо-воркшоп з SQLite»
      неможлива, бо подія перебуває у стані «Чернетка»

══════ 5. Бізнес-правило 2 — місткість події (2 місця) ══════
  ▸ Третій учасник з негайним підтвердженням
    ✗ [BusinessRuleException, правило №2] ... подія «Демо-конференція C++» вже має
      максимальну кількість (2) підтверджених учасників

══════ 6. Патерн Strategy — розрахунок вартості участі ══════
    Сценарій                  Базова          Категорійна     Динамічна
    Студент, за 40 днів       1000.00 грн     500.00 грн      750.00 грн
    Звичайний, за 1 день      1000.00 грн     1000.00 грн     1200.00 грн

══════ 8. Транзакція скасування події — ROLLBACK ══════
  ▸ Скасування події, що триває
    ↳ BEGIN TRANSACTION
    ↳ ROLLBACK — усі зміни транзакції відкочено
    ✗ [InvalidStateTransitionException] ... дію «Скасувати подію» не можна виконати у стані «Триває»
  [OK] підтверджених реєстрацій після ROLLBACK: 2 — БД не змінилася
```

Типовий сценарій у меню:
1. `13` — заповнити БД демо-даними (8 подій, 59 реєстрацій).
2. `1` — переглянути події, їхні стани та заповненість.
3. `11` — обрати, наприклад, динамічну стратегію.
4. `4` — зареєструвати учасника на подію зі станом «Реєстрацію відкрито» (вартість розраховується одразу).
5. `3` — закрити реєстрацію; спроба зареєструватися знову покаже порушення правила 1.
6. `8` — скасувати подію: консоль покаже `BEGIN` / `COMMIT` або `ROLLBACK`.
7. `12` → `4` — переглянути всі звіти.

## 6. Збирання та запуск

Потрібно:
- компілятор із підтримкою C++20 (перевірено: MSVC 14.51, Visual Studio 2026 / Build Tools);
- CMake ≥ 3.20 і Ninja (входять до складу Visual Studio);
- доступ до інтернету під час **першого** конфігурування: CMake сам завантажує SQLite 3.46.1, sqlite_orm 1.9.1 і GoogleTest 1.17.0.

### Windows: одна команда

```powershell
scripts\build.bat
```

Скрипт сам знаходить Visual Studio через `vswhere`, конфігурує проєкт (`build/`), збирає його й запускає тести.

### Вручну (Developer PowerShell / Developer Command Prompt для VS)

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```powershell
cmake --build build
```

```powershell
.\build\app\event_manager.exe --demo
```

```powershell
.\build\app\event_manager.exe --seed
```

Можна також відкрити каталог у Visual Studio / CLion / VS Code (CMake Tools) як CMake-проєкт.

### Linux / macOS (GCC ≥ 13 або Clang ≥ 17)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/app/event_manager --demo
```

> Проєкт збирався й тестувався на Windows (MSVC). Код написано на стандартному C++20 без залежностей від платформи (специфічне для Windows введення/виведення консолі винесено за `#ifdef _WIN32`), але на Linux/macOS його не перевіряли.

## 7. Тести

```powershell
ctest --test-dir build --output-on-failure
```

```powershell
.\build\tests\event_tests.exe
```

Кожен тест створює **власну файлову тестову БД** (`test_<назва тесту>.db`) з однаковими контрольованими початковими даними (3 події в різних станах і 3 реєстрації, див. `tests/TestFixture.h`) і видаляє її після завершення. Тому тести незалежні, відтворювані й можуть виконуватися паралельно (`ctest -j 8`).

| № | Тест | Що перевіряється |
|---|---|---|
| 1 | `Rule1_RegistrationAllowedOnlyWhenRegistrationOpen` | правило 1: відмова для Draft / InProgress, успіх після відкриття реєстрації |
| 2 | `Rule2_ConfirmedRegistrationsDoNotExceedCapacity` | правило 2: відмова при заповненні, лист очікування, підтвердження після звільнення місця |
| 3 | `Rule3_NoDuplicateActiveRegistrationForSameParticipant` | правило 3: дубль контакту (регістр, пробіли), повторна реєстрація після скасування |
| 4 | `PricingStrategies_CalculateCostAndCanBeSwitchedAtRuntime` | три стратегії, межі динамічної шкали, заміна стратегії в сервісі, збереження суми в БД |
| 5 | `EventState_ValidLifecycleAndRejectedTransitions` | повний життєвий цикл (з повторним відкриттям), недопустимі переходи, кінцеві стани |
| 6 | `Repository_CrudAndCriteriaQueries` | додавання, отримання за ID, колекція, вибірки за категорією / станом / датами / ціною / контактом, оновлення, каскадне видалення |
| 7 | `Transaction_CancelEventCommitsAllChanges` | COMMIT: усі реєстрації та подія скасовані, сума повернення, журнал BEGIN → COMMIT |
| 8 | `Transaction_CancelEventRollsBackOnError` | ROLLBACK: зміни всередині транзакції були, але БД повернулася до початкового стану |
| 9 | `ErrorHandling_DomainAndStorageErrorsAreDistinguished` | DomainException проти StorageException (CHECK, FOREIGN KEY, недоступний файл), валідація, цілісність даних після помилок |
| 10 | `Reports_StatisticsPopularityAndEmptySelection` | значення трьох звітів на контрольованих даних; `std::nullopt` для порожньої вибірки |
